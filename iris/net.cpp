#include "net.h"
#include "ota.h"
#include "bambu_cloud.h"
#include "bambu_mqtt.h"
#include "config.h"
#include "i18n.h"
#include "model.h"
#include "portal.h"
#include "safety.h"
#include "settings.h"
#include "webstatus.h"
#include <ESPmDNS.h>
#include <WiFi.h>
#include <esp_sntp.h>
#include <time.h>

static volatile int s_req_portal = -1;   // -1 nessuna richiesta, 0 chiudi, 1 apri
static volatile bool s_req_reset = false;
static bool s_portal_auto = false;       // aperto perché il Wi-Fi non si collegava
static volatile bool s_time_synced = false;
static void on_time_sync(struct timeval *) {
  if (!s_time_synced) Serial.println("[rete] ora sincronizzata (NTP)");
  s_time_synced = true;
}

void net_request_portal(bool on) { s_req_portal = on ? 1 : 0; }
void net_request_reset() { s_req_reset = true; }
bool net_time_synced() { return s_time_synced; }

static void set_net(NetState st, const char *msg) {
  model_lock();
  Model &m = model();
  if (m.net != st || strcmp(m.net_msg, msg) != 0) {
    m.net = st;
    strlcpy(m.net_msg, msg, sizeof(m.net_msg));
    model_touch();
    Serial.printf("[rete] %s\n", msg);
  }
  model_unlock();
}

static void open_portal(bool automatic) {
  if (portal_active()) return;
  portal_start();
  s_portal_auto = automatic;
  model_lock();
  model().portal = true;
  model_touch();
  model_unlock();
  model_push_event(EV_PORTAL_ON);
}

static void close_portal() {
  if (!portal_active()) return;
  portal_stop();
  model_lock();
  model().portal = false;
  model_touch();
  model_unlock();
  model_push_event(EV_PORTAL_OFF);
  if (settings_has_wifi() && WiFi.status() != WL_CONNECTED)
    WiFi.begin(settings().wifi_ssid.c_str(), settings().wifi_pass.c_str());
}

// Rinnova l'accesso con email e password salvate. false se serve intervento dell'utente.
static bool relogin(String &err) {
  Settings &s = settings();
  if (!s.email.length() || !s.password.length()) {
    // Configurato con token incollato: non si può rinnovare in automatico
    err = T(s.serial.length() ? S_NET_TOKEN_EXPIRED : S_NET_NO_LOGIN);
    return false;
  }
  LoginState st;
  LoginResult r = bambu_login(s.region, s.email, s.password, st, false);   // mai codici email in background
  if (r == LOGIN_OK) {
    String uid;
    if (!bambu_get_uid(s.region, st.token, uid, err)) return false;
    settings_save_token(st.token, uid);
    return true;
  }
  if (r == LOGIN_NEED_EMAIL_CODE || r == LOGIN_NEED_TFA) err = T(S_NET_LOGIN_EXPIRED);
  else err = st.error;
  return false;
}

static void net_task(void *) {
  bambu_mqtt_init();
  WiFi.persistent(false);
  WiFi.setAutoReconnect(true);
  WiFi.setHostname("iris");

  Settings &s = settings();
  {
    model_lock();
    Model &m = model();
    strlcpy(m.printer_name, s.printer_name.c_str(), sizeof(m.printer_name));
    strlcpy(m.wifi_ssid, s.wifi_ssid.c_str(), sizeof(m.wifi_ssid));
    m.configured = settings_has_wifi() && settings_has_printer();
    model_touch();
    model_unlock();
  }

  uint32_t wifi_lost_since = millis();
  uint32_t last_sta_retry = 0, next_mqtt_try = 0, mqtt_backoff = 5000;
  uint32_t next_login_try = 0, next_task_try = 0;
  int task_tries = 0;
  char task_for[24] = "";
  bool ntp_started = false, was_connected = false;

  if (!settings_has_wifi()) {
    set_net(NET_PORTAL, T(S_NET_TO_SETUP));
    open_portal(false);
  } else {
    WiFi.mode(WIFI_STA);
    WiFi.begin(s.wifi_ssid.c_str(), s.wifi_pass.c_str());
    set_net(NET_WIFI_CONNECTING, T(S_NET_WIFI));
  }

  for (;;) {
    safety_net_alive();
    portal_loop();
    // Pagina di stato su iris.local: solo col Wi-Fi di casa e hotspot chiuso (la porta 80 è una sola)
    webstatus_loop(WiFi.status() == WL_CONNECTED && !portal_active() && s_req_portal != 1);
    // http://iris.local: mDNS avviato appena c'è una rete (casa o hotspot), poi vale per entrambe
    static bool mdns = false;
    if (!mdns && (WiFi.status() == WL_CONNECTED || portal_active())) {
      mdns = MDNS.begin("iris");
      if (mdns) {
        MDNS.addService("http", "tcp", 80);
        Serial.println("[rete] mDNS: iris.local");
      }
    }

    if (s_req_reset) {
      settings_reset();
      Serial.println("[rete] configurazione cancellata");
      delay(1500);
      safety_restart();
    }
    if (portal_should_close()) close_portal();
    if (portal_active()) {   // quanti telefoni sono collegati all'hotspot (per i QR sullo schermo)
      int n = WiFi.softAPgetStationNum();
      model_lock();
      if (model().ap_clients != n) {
        model().ap_clients = n;
        model_touch();
      }
      model_unlock();
    }
    if (s_req_portal == 1) open_portal(false);
    if (s_req_portal == 0) close_portal();
    s_req_portal = -1;

    bool sta = WiFi.status() == WL_CONNECTED;
    if (sta != was_connected) {
      was_connected = sta;
      model_lock();
      strlcpy(model().ip, sta ? WiFi.localIP().toString().c_str() : "", sizeof(model().ip));
      if (sta) strlcpy(model().wifi_ssid, WiFi.SSID().c_str(), sizeof(model().wifi_ssid));
      model_touch();
      model_unlock();
      if (!sta) wifi_lost_since = millis();
      else Serial.printf("[rete] Wi-Fi collegato, IP %s\n", WiFi.localIP().toString().c_str());
    }

    if (!sta) {
      if (bambu_mqtt_connected()) bambu_mqtt_disconnect();
      if (settings_has_wifi()) {
        if (!portal_active()) {
          set_net(NET_WIFI_CONNECTING, T(S_NET_WIFI));
          if (millis() - wifi_lost_since > CFG_WIFI_TIMEOUT_S * 1000UL) open_portal(true);
        } else if (s_portal_auto && portal_idle() && WiFi.softAPgetStationNum() == 0 &&
                   millis() - last_sta_retry > 60000) {
          // Hotspot aperto da solo perché il router non rispondeva, nessuno lo sta usando:
          // riprova ogni tanto la rete salvata. Mai durante una configurazione, perché la
          // ricerca della rete disturba l'hotspot.
          last_sta_retry = millis();
          WiFi.begin(s.wifi_ssid.c_str(), s.wifi_pass.c_str());
        }
      }
      delay(20);
      continue;
    }

    // Wi-Fi collegato
    if (!ntp_started) {
      sntp_set_time_sync_notification_cb(on_time_sync);
      configTzTime(CFG_TIMEZONE, CFG_NTP1, CFG_NTP2);
      ntp_started = true;
    }
    // Hotspot aperto da solo (router spento) e il router è tornato: chiudilo, ma solo se
    // nessuno sta configurando. Durante la configurazione resta acceso fino alla fine.
    if (portal_active() && s_portal_auto && portal_idle() && settings_has_printer() &&
        WiFi.softAPgetStationNum() == 0)
      close_portal();

    // Aggiornamento in corso: la memoria serve a scaricare il firmware
    if (ota_pause_requested()) {
      if (bambu_mqtt_connected()) bambu_mqtt_disconnect();
      ota_pause_ack(true);
      delay(20);
      continue;
    }
    ota_pause_ack(false);

    if (!settings_has_printer()) {
      set_net(NET_PORTAL, T(S_NET_ACCOUNT_SETUP));
      if (!portal_active()) open_portal(false);
      delay(20);
      continue;
    }

    // Token mancante o vecchio (scade dopo ~3 mesi): rinnovalo
    // Età del token: solo con l'ora vera (NTP). Prima della sincronizzazione l'orologio parte
    // dall'ora di compilazione, che può essere precedente al token: la sottrazione senza segno
    // diventava enorme e faceva rifare il login a ogni avvio (con email di codice inutili).
    time_t now = time(nullptr);
    bool token_old = s_time_synced && s.token_time > 1700000000UL && now > (time_t)s.token_time &&
                     (uint32_t)(now - s.token_time) > 80UL * 24 * 3600;
    if ((!s.token.length() || !s.uid.length() || token_old) && millis() >= next_login_try) {
      set_net(NET_LOGIN, T(S_NET_CLOUD_LOGIN));
      String err;
      if (!relogin(err)) {
        next_login_try = millis() + 5 * 60000UL;
        if (!s.token.length()) {
          set_net(NET_ERROR, err.c_str());
          delay(20);
          continue;
        }
      }
    }
    if (!s.token.length()) {
      delay(50);
      continue;
    }

    if (!bambu_mqtt_connected()) {
      if (millis() >= next_mqtt_try) {
        set_net(NET_MQTT_CONNECTING, T(S_NET_PRINTER));
        MqttResult r = bambu_mqtt_connect(s.region, s.uid, s.token, s.serial);
        if (r == MQTT_OK) {
          mqtt_backoff = 5000;
          set_net(NET_ONLINE, T(S_CONNECTED));
        } else {
          if (r == MQTT_AUTH_FAILED) {
            settings_clear_token();   // al prossimo giro rifà il login
            next_login_try = 0;
          }
          set_net(NET_ERROR, T(r == MQTT_AUTH_FAILED ? S_NET_MQTT_DENIED : S_NET_CLOUD_DOWN));
          next_mqtt_try = millis() + mqtt_backoff;
          mqtt_backoff = min<uint32_t>(mqtt_backoff * 2, 120000);
        }
      }
    } else {
      bambu_mqtt_loop();
      set_net(NET_ONLINE, T(S_CONNECTED));
    }

    // Peso stimato della stampa in corso (dalla cronologia cloud)
    char task[24];
    if (model_job_needs_weights(task, sizeof(task))) {
      if (strcmp(task, task_for) != 0) {
        strlcpy(task_for, task, sizeof(task_for));
        task_tries = 0;
        next_task_try = millis() + 5000;   // lascia al cloud il tempo di registrare la stampa
      }
      if (task_tries < 15 && millis() >= next_task_try) {
        task_tries++;
        next_task_try = millis() + 20000;
        model_lock();
        bool ams = model().ams_present;
        int active = model().active_slot;
        model_unlock();
        String id;
        float w[SLOT_COUNT];
        if (bambu_latest_task(s.region, s.token, s.serial, ams, active, id, w)) {
          // Accetta se l'id coincide; dopo alcuni tentativi accetta comunque l'ultima stampa
          if (id == task || task[0] == 0 || task_tries >= 4) model_set_job_weights(task, w);
        }
      }
    }
    delay(10);
  }
}

void net_start() {
  xTaskCreatePinnedToCore(net_task, "net", 16384, nullptr, 3, nullptr, 0);
}
