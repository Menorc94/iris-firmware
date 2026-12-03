#include "portal.h"
#include "portal_page.h"
#include "bambu_cloud.h"
#include "bambu_mqtt.h"
#include "config.h"
#include "i18n.h"
#include "model.h"
#include "settings.h"
#include <DNSServer.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>

static WebServer s_web(80);
static DNSServer s_dns;
static bool s_active = false;
static char s_ap_pass[9] = "";

// ------------------------------------------------------------------ bozza
// Quello che l'utente scrive resta qui (in RAM) anche se chiude la pagina.
static String d_ssid, d_wpass, d_email, d_bpass, d_region = "global", d_token;

// ------------------------------------------------------------------ procedura di collegamento
enum Stage { ST_IDLE, ST_WIFI, ST_LOGIN, ST_CODE, ST_CODE_CHECK, ST_PRINTERS, ST_CHOOSE, ST_DONE, ST_ERROR };
static const char *STAGE_NAME[] = {"idle", "wifi", "login", "code", "code_check", "printers", "choose", "done", "error"};
static Stage s_stage = ST_IDLE;
static String s_msg;             // messaggio per la pagina
static bool s_token_hint = false;
static uint32_t s_t0 = 0, s_done_at = 0;
static String s_code;
static LoginState s_login;
static String s_token, s_uid;
static JsonDocument s_printers;  // elenco quando l'account ne ha più di una
static String s_choice;

// ------------------------------------------------------------------ elenco reti
struct Net { String ssid; int rssi; bool lock; uint8_t ch; };
static Net s_nets[20];
static int s_nnets = 0;
static bool s_scanning = false;

static void screen_msg(const char *m) {
  model_lock();
  strlcpy(model().setup_msg, m, sizeof(model().setup_msg));
  model_touch();
  model_unlock();
}

// Scritta tradotta con un parametro (es. "Collegamento a %s…")
static String fmt(int id, const String &arg) {
  char b[200];
  snprintf(b, sizeof(b), T(id), arg.c_str());
  return String(b);
}
static void set_stage(Stage st, const String &msg, const char *screen = nullptr) {
  s_stage = st;
  s_msg = msg;
  if (screen) screen_msg(screen);
  Serial.printf("[portale] %s: %s\n", STAGE_NAME[st], msg.c_str());
}

static void collect_scan(int n) {
  s_nnets = 0;
  for (int i = 0; i < n && s_nnets < 20; i++) {
    String ssid = WiFi.SSID(i);
    if (!ssid.length()) continue;
    bool dup = false;
    for (int j = 0; j < s_nnets; j++) if (s_nets[j].ssid == ssid) { dup = true; break; }
    if (dup) continue;
    s_nets[s_nnets++] = {ssid, (int)WiFi.RSSI(i), WiFi.encryptionType(i) != WIFI_AUTH_OPEN, (uint8_t)WiFi.channel(i)};
  }
  // ordina per segnale, la più forte per prima
  for (int i = 0; i < s_nnets; i++)
    for (int j = i + 1; j < s_nnets; j++)
      if (s_nets[j].rssi > s_nets[i].rssi) std::swap(s_nets[i], s_nets[j]);
  WiFi.scanDelete();
}

// ------------------------------------------------------------------ handler HTTP
static void send_json(JsonDocument &d) {
  String out;
  serializeJson(d, out);
  s_web.sendHeader("Cache-Control", "no-store");
  s_web.send(200, "application/json", out);
}

static bool body(JsonDocument &d) { return deserializeJson(d, s_web.arg("plain")) == DeserializationError::Ok; }

static void reply_ok(bool ok = true, const String &err = "") {
  JsonDocument d;
  d["ok"] = ok;
  if (err.length()) d["error"] = err;
  send_json(d);
}

static void redirect_home() {
  s_web.sendHeader("Location", "http://192.168.4.1/", true);
  s_web.send(302, "text/plain", "");
}

static void h_draft_get() {
  JsonDocument d;
  d["ssid"] = d_ssid;
  d["wpass"] = d_wpass;
  d["email"] = d_email;
  d["bpass"] = d_bpass;
  d["region"] = d_region;
  send_json(d);
}

static void h_draft_set() {
  JsonDocument b;
  if (!body(b)) return reply_ok(false);
  if (b["ssid"].is<const char *>()) d_ssid = b["ssid"].as<const char *>();
  if (b["wpass"].is<const char *>()) d_wpass = b["wpass"].as<const char *>();
  if (b["email"].is<const char *>()) d_email = b["email"].as<const char *>();
  if (b["bpass"].is<const char *>()) d_bpass = b["bpass"].as<const char *>();
  if (b["region"].is<const char *>()) d_region = b["region"].as<const char *>();
  reply_ok();
}

static void h_networks() {
  if (s_web.hasArg("rescan") && !s_scanning) {
    WiFi.scanNetworks(true);   // asincrona: il risultato arriva in portal_loop
    s_scanning = true;
  }
  JsonDocument d;
  d["scanning"] = s_scanning;
  JsonArray a = d["list"].to<JsonArray>();
  for (int i = 0; i < s_nnets; i++) {
    JsonObject o = a.add<JsonObject>();
    o["ssid"] = s_nets[i].ssid;
    o["rssi"] = s_nets[i].rssi;
    o["lock"] = s_nets[i].lock;
  }
  send_json(d);
}

static bool busy() { return s_stage == ST_WIFI || s_stage == ST_LOGIN || s_stage == ST_CODE_CHECK || s_stage == ST_PRINTERS; }

static void h_connect() {
  if (busy()) return reply_ok();   // già in corso (doppio tocco)
  JsonDocument b;
  if (!body(b)) return reply_ok(false, T(S_P_BAD_REQUEST));
  d_ssid = b["ssid"] | "";
  d_wpass = b["wpass"] | "";
  d_email = b["email"] | "";
  d_bpass = b["bpass"] | "";
  d_region = b["region"] | "global";
  d_token = b["token"] | "";
  d_email.trim();   // spazi copiati per sbaglio all'inizio o alla fine
  d_bpass.trim();
  d_token.trim();
  if (!d_ssid.length()) return reply_ok(false, T(S_P_PICK_WIFI));
  if (!d_token.length() && (!d_email.length() || !d_bpass.length()))
    return reply_ok(false, T(S_P_NEED_LOGIN));
  s_token_hint = false;
  s_token = "";
  s_uid = "";
  s_choice = "";
  s_t0 = millis();
  if (WiFi.status() == WL_CONNECTED && WiFi.SSID() == d_ssid) {
    set_stage(ST_LOGIN, T(S_P_LOGIN), T(S_P_LOGIN));
  } else {
    WiFi.disconnect(false, false);
    WiFi.begin(d_ssid.c_str(), d_wpass.c_str());
    set_stage(ST_WIFI, fmt(S_P_CONNECTING_TO_FMT, d_ssid), T(S_P_WIFI_SCREEN));
  }
  reply_ok();
}

static void h_code() {
  JsonDocument b;
  if (!body(b) || s_stage != ST_CODE) return reply_ok(false, T(S_P_NO_CODE));
  s_code = b["code"] | "";
  s_code.trim();
  if (s_code.length() < 4) return reply_ok(false, T(S_P_ENTER_CODE));
  set_stage(ST_CODE_CHECK, T(S_P_CHECK_CODE), T(S_P_CHECK_CODE));
  reply_ok();
}

static void h_choose() {
  JsonDocument b;
  if (!body(b) || s_stage != ST_CHOOSE) return reply_ok(false);
  s_choice = b["serial"] | "";
  set_stage(ST_PRINTERS, T(S_P_SAVING));
  reply_ok();
}

static void h_status() {
  JsonDocument d;
  d["stage"] = STAGE_NAME[s_stage];
  d["msg"] = s_msg;
  if (s_token_hint) d["token_hint"] = true;
  if (s_stage == ST_CHOOSE) d["printers"] = s_printers.as<JsonArrayConst>();
  if (s_stage == ST_DONE) d["printer"] = settings().printer_name;
  send_json(d);
}

// Lingua scelta in cima alla pagina: vale subito anche per lo schermo e per i messaggi qui sotto
static void h_lang() {
  JsonDocument b;
  Lang l;
  if (!body(b) || !i18n_parse(b["lang"] | "", l)) return reply_ok(false, T(S_P_BAD_REQUEST));
  i18n_change(l);
  if (s_stage == ST_IDLE) screen_msg(T(S_TAP_OTHER_QR));
  reply_ok();
}

static void h_i18n() {
  s_web.sendHeader("Cache-Control", "no-store");
  s_web.send(200, "application/javascript; charset=utf-8", i18n_web_js());
}

// ------------------------------------------------------------------ passi della procedura
static void save_and_finish(const char *serial, const char *name) {
  Settings &s = settings();
  s.wifi_ssid = d_ssid;
  s.wifi_pass = d_wpass;
  s.email = d_email;
  s.password = d_token.length() ? "" : d_bpass;   // con token non serve (e non c'è) la password
  s.region = d_region;
  s.serial = serial;
  s.printer_name = name;
  settings_save();
  settings_save_token(s_token, s_uid);

  bambu_mqtt_disconnect();   // si ricollega con i nuovi dati
  model_lock();
  Model &m = model();
  strlcpy(m.printer_name, name, sizeof(m.printer_name));
  strlcpy(m.wifi_ssid, d_ssid.c_str(), sizeof(m.wifi_ssid));
  m.configured = true;
  m.net = NET_MQTT_CONNECTING;
  strlcpy(m.net_msg, T(S_NET_PRINTER), sizeof(m.net_msg));
  model_touch();
  model_unlock();
  model_push_event(EV_CONFIG_SAVED);

  s_done_at = millis();
  set_stage(ST_DONE, fmt(S_P_CONNECTED_TO_FMT, name), T(S_CONNECTED));
}

static void fail(const String &msg, const char *screen = nullptr) {
  // Se il Wi-Fi non si è collegato, ferma i tentativi: mentre la scheda cerca la rete su
  // tutti i canali l'hotspot diventa instabile e il telefono potrebbe staccarsi.
  if (WiFi.status() != WL_CONNECTED) WiFi.disconnect(false, false);
  set_stage(ST_ERROR, msg, screen ? screen : T(S_P_ERROR_SCREEN));
}

static void step_login_result(LoginResult r) {
  if (r == LOGIN_OK) {
    s_token = s_login.token;
    set_stage(ST_PRINTERS, T(S_P_FIND_PRINTER), T(S_P_FIND_PRINTER));
  } else if (r == LOGIN_NEED_EMAIL_CODE) {
    set_stage(ST_CODE, T(S_P_CODE_SENT), T(S_P_CODE_SCREEN));
  } else if (r == LOGIN_NEED_TFA) {
    s_token_hint = true;
    fail(T(S_P_TFA));
  } else {
    fail(s_login.error.length() ? s_login.error : String(T(S_P_LOGIN_FAILED)));
  }
}

static void run_steps() {
  switch (s_stage) {
    case ST_WIFI: {
      wl_status_t st = WiFi.status();
      uint32_t el = millis() - s_t0;
      if (st == WL_CONNECTED) {
        Serial.printf("[portale] Wi-Fi ok, IP %s\n", WiFi.localIP().toString().c_str());
        set_stage(ST_LOGIN, T(S_P_LOGIN), T(S_P_LOGIN));
      } else if (el > 25000 || (el > 10000 && (st == WL_CONNECT_FAILED || st == WL_NO_SSID_AVAIL))) {
        fail(fmt(S_P_WIFI_FAILED_FMT, d_ssid));
      }
      break;
    }
    case ST_LOGIN:
      s_login = LoginState();
      if (d_token.length()) {
        // Accesso con token incollato: ripulisci quello che si copia di solito insieme
        String t = d_token;
        t.trim();
        if (t.startsWith("Bearer ")) t = t.substring(7);
        if (t.startsWith("token=")) t = t.substring(6);
        int semi = t.indexOf(';');
        if (semi > 0) t = t.substring(0, semi);
        t.replace("\"", "");
        t.trim();
        s_login.token = t;
        step_login_result(LOGIN_OK);
      } else {
        step_login_result(bambu_login(d_region, d_email, d_bpass, s_login));
      }
      break;
    case ST_CODE_CHECK: {
      LoginResult r = bambu_login_code(d_region, d_email, s_code, s_login);
      if (r == LOGIN_ERROR) set_stage(ST_CODE, T(S_P_CODE_BAD), T(S_P_CODE_SCREEN));
      else step_login_result(r);
      break;
    }
    case ST_PRINTERS: {
      String err;
      if (!s_uid.length() && !bambu_get_uid(d_region, s_token, s_uid, err)) {
        fail(fmt(d_token.length() ? S_P_TOKEN_BAD_FMT : S_P_ACCOUNT_FMT, err));
        break;
      }
      if (s_choice.length()) {   // scelta fatta dall'elenco
        for (JsonObject p : s_printers.as<JsonArray>())
          if (s_choice == (const char *)(p["dev_id"] | "")) return save_and_finish(p["dev_id"] | "", p["name"] | "");
        fail(T(S_P_PRINTER_NOT_FOUND));
        break;
      }
      if (!bambu_list_printers(d_region, s_token, s_printers, err)) {
        fail(fmt(S_P_PRINTERS_FAILED_FMT, err));
        break;
      }
      int n = s_printers.as<JsonArray>().size();
      if (n == 0) fail(T(S_P_NO_PRINTERS));
      else if (n == 1) save_and_finish(s_printers[0]["dev_id"] | "", s_printers[0]["name"] | "");
      else set_stage(ST_CHOOSE, T(S_P_CHOOSE), T(S_P_CHOOSE_SCREEN));
      break;
    }
    default:
      break;
  }
}

// ------------------------------------------------------------------ avvio / arresto
static void load_ap_password() {
  // Password fissa per ogni schermo: il telefono la ricorda e si ricollega senza rifare il QR
  Preferences p;
  p.begin("ap", false);
  String pw = p.getString("pass", "");
  if (pw.length() != 8) {
    snprintf(s_ap_pass, sizeof(s_ap_pass), "%08lu", (unsigned long)(esp_random() % 100000000UL));
    p.putString("pass", s_ap_pass);
  } else {
    strlcpy(s_ap_pass, pw.c_str(), sizeof(s_ap_pass));
  }
  p.end();
}

void portal_start() {
  if (s_active) return;
  load_ap_password();

  // Bozza iniziale dai dati salvati (riconfigurazione)
  Settings &s = settings();
  if (!d_ssid.length()) d_ssid = s.wifi_ssid;
  if (!d_wpass.length()) d_wpass = s.wifi_pass;
  if (!d_email.length()) d_email = s.email;
  if (!d_bpass.length()) d_bpass = s.password;
  if (s.region.length()) d_region = s.region;
  s_stage = ST_IDLE;
  s_msg = "";

  // Scansione prima di accendere l'hotspot: lo mettiamo sul canale della rete più forte,
  // così quando la scheda si collega al router non deve cambiare canale (e il telefono non cade).
  WiFi.mode(WIFI_AP_STA);
  collect_scan(WiFi.scanNetworks(false, false));
  uint8_t ch = 1;
  for (int i = 0; i < s_nnets; i++)
    if (s_nets[i].ssid == d_ssid) { ch = s_nets[i].ch; break; }
  if (ch == 1 && s_nnets) ch = s_nets[0].ch;
  if (!d_ssid.length() && s_nnets) d_ssid = s_nets[0].ssid;   // preseleziona la più forte

  WiFi.softAP(CFG_AP_SSID, s_ap_pass, ch);
  WiFi.setSleep(false);   // hotspot più stabile (niente risparmio energetico della radio)
  delay(100);
  s_dns.setErrorReplyCode(DNSReplyCode::NoError);
  s_dns.start(53, "*", WiFi.softAPIP());

  static bool routes = false;
  if (!routes) {
    routes = true;
    s_web.on("/", HTTP_GET, [] {
      s_web.sendHeader("Cache-Control", "no-store");
      s_web.send_P(200, "text/html; charset=utf-8", PORTAL_HTML);
    });
    s_web.on("/api/draft", HTTP_GET, h_draft_get);
    s_web.on("/api/draft", HTTP_POST, h_draft_set);
    s_web.on("/api/networks", HTTP_GET, h_networks);
    s_web.on("/api/connect", HTTP_POST, h_connect);
    s_web.on("/api/code", HTTP_POST, h_code);
    s_web.on("/api/choose", HTTP_POST, h_choose);
    s_web.on("/api/status", HTTP_GET, h_status);
    s_web.on("/api/lang", HTTP_POST, h_lang);
    s_web.on("/i18n.js", HTTP_GET, h_i18n);
    // Verifiche di connessione dei sistemi operativi: rispondiamo "tutto ok", così il telefono
    // NON apre la finestra captive (che su iOS si chiude quando l'app va in background e fa
    // perdere tutto) e resta collegato all'hotspot. La pagina si apre in Safari/Chrome col QR 2.
    static const char APPLE_OK[] = "<HTML><HEAD><TITLE>Success</TITLE></HEAD><BODY>Success</BODY></HTML>";
    for (const char *u : {"/hotspot-detect.html", "/library/test/success.html"})   // iOS / macOS
      s_web.on(u, [] { s_web.send(200, "text/html", APPLE_OK); });
    for (const char *u : {"/generate_204", "/gen_204"})                              // Android / Chrome
      s_web.on(u, [] { s_web.send(204, "text/plain", ""); });
    s_web.on("/connecttest.txt", [] { s_web.send(200, "text/plain", "Microsoft Connect Test"); });  // Windows
    s_web.on("/ncsi.txt", [] { s_web.send(200, "text/plain", "Microsoft NCSI"); });
    s_web.on("/success.txt", [] { s_web.send(200, "text/plain", "success\n"); });                  // Firefox
    s_web.onNotFound(redirect_home);
  }
  s_web.begin();
  s_active = true;
  screen_msg(T(S_TAP_OTHER_QR));
  Serial.printf("[portale] hotspot \"%s\" password %s canale %d, %d reti trovate\n", CFG_AP_SSID, s_ap_pass, ch, s_nnets);
}

void portal_stop() {
  if (!s_active) return;
  s_web.stop();
  s_dns.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  s_active = false;
  s_stage = ST_IDLE;
  Serial.println("[portale] chiuso");
}

bool portal_active() { return s_active; }

void portal_loop() {
  if (!s_active) return;
  s_dns.processNextRequest();
  s_web.handleClient();
  if (s_scanning) {
    int n = WiFi.scanComplete();
    if (n >= 0) {
      collect_scan(n);
      s_scanning = false;
    } else if (n == WIFI_SCAN_FAILED) {
      s_scanning = false;
    }
  }
  run_steps();
}

const char *portal_ap_password() { return s_ap_pass; }

// Lascia alla pagina il tempo di vedere "Collegato" prima di spegnere l'hotspot
bool portal_should_close() { return s_active && s_stage == ST_DONE && millis() - s_done_at > 15000; }

// Nessuna configurazione in corso (nessuno ha premuto "Collega")
bool portal_idle() { return s_stage == ST_IDLE; }
