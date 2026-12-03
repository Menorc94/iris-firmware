// Aggiornamento OTA da GitHub.
//
// 1. GET https://api.github.com/repos/<CFG_OTA_REPO>/releases/latest -> tag + file .bin allegato
// 2. se il tag è più nuovo di FW_VERSION scarica il .bin (GitHub reindirizza su un altro dominio)
//    e lo scrive nello slot OTA libero (app0/app1) con la libreria Update
// 3. al riavvio il bootloader prova il firmware nuovo; se non arriva a confermarsi
//    (ota_loop) e la scheda si riavvia, il bootloader torna da solo al firmware vecchio.
//
// HTTPS con il bundle di certificati Mozilla incluso nel core ESP32 (nessun setInsecure).
// Finché Update.end() non va a buon fine il firmware attuale non viene toccato.
#include "ota.h"
#include "config.h"
#include "safety.h"
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <Update.h>
#include <WiFi.h>
#include <esp_ota_ops.h>

static volatile OtaPhase s_phase = OTA_IDLE;
static volatile int s_pct = 0;
static char s_ver[24] = "";
static TaskHandle_t s_task = nullptr;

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

// Legge tag e indirizzo del .bin dall'ultima release
static bool fetch_latest(NetworkClientSecure &client, String &tag, String &url, int &size) {
  HTTPClient http;
  http_setup(http);
  if (!http.begin(client, "https://api.github.com/repos/" CFG_OTA_REPO "/releases/latest")) return false;
  http.addHeader("Accept", "application/vnd.github+json");
  int code = http.GET();
  Serial.printf("[ota] GitHub releases/latest -> %d\n", code);
  if (code != 200) {
    http.end();
    return false;
  }
  JsonDocument filter;
  filter["tag_name"] = true;
  filter["assets"][0]["name"] = true;
  filter["assets"][0]["browser_download_url"] = true;
  filter["assets"][0]["size"] = true;
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, http.getStream(), DeserializationOption::Filter(filter));
  http.end();
  if (err) {
    Serial.printf("[ota] JSON: %s\n", err.c_str());
    return false;
  }
  tag = doc["tag_name"] | "";
  // Il firmware per l'OTA si chiama iris.bin; in mancanza va bene un altro .bin che non sia
  // l'immagine completa per il primo flash
  for (JsonObject a : doc["assets"].as<JsonArray>()) {
    String n = a["name"] | "";
    if (!n.endsWith(".bin") || n.indexOf("full") >= 0 || n.indexOf("merged") >= 0) continue;
    if (url.isEmpty() || n == "iris.bin") {
      url = a["browser_download_url"] | "";
      size = a["size"] | 0;
    }
  }
  return tag.length() > 0;
}

static bool download_and_flash(NetworkClientSecure &client, const String &url, int expected) {
  HTTPClient http;
  http_setup(http);
  if (!http.begin(client, url)) return false;
  int code = http.GET();   // 302 verso il dominio dei file: lo segue da solo
  int len = http.getSize();
  Serial.printf("[ota] download -> %d, %d byte\n", code, len);
  if (code != 200 || len <= 0 || (expected > 0 && len != expected)) {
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
  NetworkClientSecure client;
  client.useBuiltinCACertBundle();
  client.setHandshakeTimeout(20);
  String tag, url;
  int size = 0;
  if (WiFi.status() != WL_CONNECTED) fail("Wi-Fi non collegato");
  else if (!fetch_latest(client, tag, url, size)) fail("release non trovata");
  else {
    strlcpy(s_ver, tag.c_str() + (tag[0] == 'v' || tag[0] == 'V' ? 1 : 0), sizeof(s_ver));
    Serial.printf("[ota] ultima release %s\n", tag.c_str());
    if (ver_num(tag.c_str()) <= ver_num(FW_VERSION)) {
      s_phase = OTA_LATEST;
    } else if (url.isEmpty()) {
      fail("nessun .bin nella release");
    } else {
      s_pct = 0;
      s_phase = OTA_DOWNLOADING;
      if (download_and_flash(client, url, size)) {
        Serial.println("[ota] fatto, riavvio");
        s_phase = OTA_DONE;
        vTaskDelay(pdMS_TO_TICKS(2000));   // il tempo di leggere "Fatto, riavvio…"
        safety_restart();
      } else {
        fail("download o scrittura");
      }
    }
  }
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
