// Aggiornamento OTA da GitHub.
//
// 1. GET https://github.com/<CFG_OTA_REPO>/releases/latest/download/iris.bin SENZA seguire il redirect:
//    l'indirizzo in "Location" contiene il tag (.../releases/download/v1.2.3/iris.bin).
//    Fino alla 1.2.1 si leggeva il JSON di api.github.com: circa 10 KB, ma la connessione cadeva dopo
//    i primi 3 KB ("JSON: IncompleteInput" -> "Aggiornamento non riuscito"). Non tornare a quel metodo.
// 2. se il tag è più nuovo di FW_VERSION scarica il .bin (GitHub reindirizza su un altro dominio)
//    e lo scrive nello slot OTA libero (app0/app1) con la libreria Update
// 3. al riavvio il bootloader prova il firmware nuovo; se non arriva a confermarsi
//    (ota_loop) e la scheda si riavvia, il bootloader torna da solo al firmware vecchio.
//
// HTTPS con il bundle di certificati Mozilla incluso nel core ESP32 (nessun setInsecure).
// Ogni passo si prova 3 volte. Il TLS usa solo memoria interna (~40 KB a connessione): durante il
// download la connessione a Bambu e il widget stanno fermi (ota_pause_*).
// Finché Update.end() non va a buon fine il firmware attuale non viene toccato.
#include "ota.h"
#include "config.h"
#include "safety.h"
#include "widget.h"
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <Update.h>
#include <WiFi.h>
#include <esp_heap_caps.h>
#include <esp_ota_ops.h>

#define OTA_TRIES      3
#define OTA_MEM_OK     85000   // memoria interna libera che basta per controllare senza fermare Bambu

static volatile OtaPhase s_phase = OTA_IDLE;
static volatile int s_pct = 0;
static char s_ver[24] = "";
static TaskHandle_t s_task = nullptr;

// Pausa della connessione a Bambu: la chiede l'OTA, la conferma il task di rete
static volatile bool s_pause = false, s_paused = false;
bool ota_pause_requested() { return s_pause; }
void ota_pause_ack(bool paused) { s_paused = paused; }

static void pause_net() {
  s_pause = true;
  uint32_t t0 = millis();
  while ((!s_paused || widget_busy()) && millis() - t0 < 25000) vTaskDelay(pdMS_TO_TICKS(50));
}

static void log_net(const char *what, int code, NetworkClientSecure &client) {
  char e[80] = "";
  int tls = client.lastError(e, sizeof(e));   // -141 = memoria insufficiente
  Serial.printf("[ota] %s -> %d (tls %d, memoria interna %u, blocco %u)\n", what, code, tls,
                heap_caps_get_free_size(MALLOC_CAP_INTERNAL), heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL));
}

OtaStatus ota_status() {
  OtaStatus st;
  st.phase = s_phase;
  st.percent = s_pct;
  strlcpy(st.version, s_ver, sizeof(st.version));
  return st;
}

// "v1.2.3" -> 1002003 (fino a 999 per parte)
static long ver_num(const char *v) {
  while (*v && !isdigit((unsigned char)*v)) v++;
  int a = 0, b = 0, c = 0;
  sscanf(v, "%d.%d.%d", &a, &b, &c);
  return a * 1000000L + b * 1000L + c;
}

static void fail(const char *why) {
  Serial.printf("[ota] non riuscito: %s\n", why);
  s_phase = OTA_FAILED;
}

static void http_setup(HTTPClient &http) {
  http.setUserAgent("Iris-OTA/" FW_VERSION);
  http.setTimeout(20000);
  http.setConnectTimeout(15000);
  http.useHTTP10(true);   // niente "chunked": il corpo si legge così com'è
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
}

// Tag e indirizzo di iris.bin dell'ultima release, dal redirect di GitHub (nessun corpo da leggere)
static bool fetch_latest(String &tag, String &url) {
  String u = "https://github.com/" CFG_OTA_REPO "/releases/latest/download/iris.bin";
  for (int hop = 0; hop < 3; hop++) {   // di solito ne basta uno; due se il repository cambia nome
    NetworkClientSecure client;
    client.useBuiltinCACertBundle();
    client.setHandshakeTimeout(20);
    HTTPClient http;
    http_setup(http);
    http.setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);
    if (!http.begin(client, u)) return false;
    int code = http.GET();
    String loc = http.getLocation();
    log_net("ultima release", code, client);
    http.end();
    if ((code != 301 && code != 302 && code != 307 && code != 308) || !loc.startsWith("https://github.com/")) return false;
    int a = loc.indexOf("/releases/download/");
    if (a >= 0) {
      a += strlen("/releases/download/");
      int b = loc.indexOf('/', a);
      if (b <= a) return false;
      tag = loc.substring(a, b);
      url = loc;
      return ver_num(tag.c_str()) > 0;
    }
    u = loc;
  }
  return false;
}

static bool download_and_flash(const String &url) {
  NetworkClientSecure client;
  client.useBuiltinCACertBundle();
  client.setHandshakeTimeout(20);
  s_pct = 0;
  HTTPClient http;
  http_setup(http);
  if (!http.begin(client, url)) return false;
  int code = http.GET();   // 302 verso il dominio dei file: lo segue da solo
  int len = http.getSize();
  log_net("download", code, client);
  Serial.printf("[ota] %d byte da scaricare\n", len);
  if (code != 200 || len <= 0) {
    http.end();
    return false;
  }
  if (!Update.begin(len, U_FLASH)) {
    Serial.printf("[ota] Update.begin: %s\n", Update.errorString());
    http.end();
    return false;
  }
  NetworkClient *stream = http.getStreamPtr();
  static uint8_t buf[4096];
  int done = 0;
  uint32_t last_data = millis();
  while (done < len) {
    if (!http.connected() && !stream->available()) break;
    size_t avail = stream->available();
    if (avail) {
      int n = stream->readBytes(buf, min(avail, sizeof(buf)));
      if (n > 0) {
        if (Update.write(buf, n) != (size_t)n) {
          Serial.printf("[ota] scrittura: %s\n", Update.errorString());
          break;
        }
        done += n;
        s_pct = (int)((int64_t)done * 100 / len);
        last_data = millis();
      }
    } else if (millis() - last_data > 20000) {
      Serial.println("[ota] download fermo da 20 s");
      break;
    }
    vTaskDelay(1);   // lascia girare gli altri task e il watchdog
  }
  http.end();
  if (done != len) {
    Serial.printf("[ota] interrotto a %d byte su %d\n", done, len);
    Update.abort();   // lo slot nuovo resta inutilizzato, il firmware attuale non cambia
    return false;
  }
  if (!Update.end(true)) {   // verifica e imposta lo slot nuovo per il prossimo avvio
    Serial.printf("[ota] Update.end: %s\n", Update.errorString());
    return false;
  }
  return true;
}

static void ota_task(void *) {
  Serial.printf("[ota] controllo aggiornamenti (installata %s, heap %u)\n", FW_VERSION, ESP.getFreeHeap());
  String tag, url;
  bool found = false;
  if (WiFi.status() != WL_CONNECTED) {
    fail("Wi-Fi non collegato");
  } else {
    for (int i = 0; i < OTA_TRIES && !found; i++) {
      if (i) vTaskDelay(pdMS_TO_TICKS(2000));
      // Poca memoria, o primo tentativo andato male: libera quella della connessione a Bambu
      if (!s_pause && (i || heap_caps_get_free_size(MALLOC_CAP_INTERNAL) < OTA_MEM_OK)) pause_net();
      found = fetch_latest(tag, url);
    }
    if (!found) {
      fail("release non trovata");
    } else {
      strlcpy(s_ver, tag.c_str() + (tag[0] == 'v' || tag[0] == 'V' ? 1 : 0), sizeof(s_ver));
      Serial.printf("[ota] ultima release %s\n", tag.c_str());
      if (ver_num(tag.c_str()) <= ver_num(FW_VERSION)) {
        s_phase = OTA_LATEST;
      } else {
        s_phase = OTA_DOWNLOADING;
        if (!s_pause) pause_net();
        bool ok = false;
        for (int i = 0; i < OTA_TRIES && !ok; i++) {
          if (i) vTaskDelay(pdMS_TO_TICKS(3000));
          ok = download_and_flash(url);
        }
        if (ok) {
          Serial.println("[ota] fatto, riavvio");
          s_phase = OTA_DONE;
          vTaskDelay(pdMS_TO_TICKS(2000));   // il tempo di leggere "Fatto, riavvio…"
          safety_restart();
        } else {
          fail("download o scrittura");
        }
      }
    }
  }
  s_pause = false;
  s_task = nullptr;

  vTaskDelete(nullptr);
}

void ota_start() {
  if (s_task || s_phase == OTA_CHECKING || s_phase == OTA_DOWNLOADING || s_phase == OTA_DONE) return;
  s_phase = OTA_CHECKING;
  s_pct = 0;
  s_ver[0] = 0;
  // core 0 come la rete; stack ampio per TLS
  if (xTaskCreatePinnedToCore(ota_task, "ota", 12288, nullptr, 2, &s_task, 0) != pdPASS) {
    s_task = nullptr;
    fail("task");
  }
}

// ------------------------------------------------------------------ rollback
// Il core Arduino di solito conferma subito il firmware all'avvio. Con questa funzione la
// conferma la dà ota_loop(): solo dopo 30 s di funzionamento con il Wi-Fi collegato (o dopo
// 10 minuti comunque). Se prima la scheda si riavvia (crash, watchdog...), il bootloader
// torna al firmware precedente.
extern "C" bool verifyRollbackLater() { return true; }

void ota_loop() {
  static bool checked = false;
  if (checked) return;
  uint32_t up = millis();
  if (up < 30000 || (WiFi.status() != WL_CONNECTED && up < 600000)) return;
  checked = true;
  esp_ota_img_states_t st;
  const esp_partition_t *run = esp_ota_get_running_partition();
  if (esp_ota_get_state_partition(run, &st) == ESP_OK && st == ESP_OTA_IMG_PENDING_VERIFY) {
    esp_ota_mark_app_valid_cancel_rollback();
    Serial.printf("[ota] firmware %s confermato (%s)\n", FW_VERSION, run->label);
  }
}
