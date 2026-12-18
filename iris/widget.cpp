// Widget iPhone: Iris manda il suo stato a https://ntfy.sh/<canale> (POST, JSON compatto < 2 KB).
// Il widget sul telefono (es. Scriptable) legge l'ultimo messaggio del canale.
//
// Quando: subito dopo l'accensione della funzione; 3 s dopo che una stampa inizia, finisce o
// cambia la bobina; ogni 5 minuti durante una stampa o se qualcosa è cambiato, altrimenti ogni
// 10 minuti. ntfy.sh gratuito accetta 250 messaggi al giorno: uno ogni 5 minuti fisso sarebbero
// 288, così invece una giornata senza stampe ne usa circa 150. Se l'invio non riesce si riprova al giro successivo.
//
// Niente dati privati: solo versione, ora, bobine, archivio, stampe e sensore. Mai account, password,
// token, numero di serie, nome della rete o indirizzi IP.
//
// Gira in un task suo (core 0, priorità bassa): l'interfaccia (core 1) e il task di rete non
// aspettano mai ntfy.sh. Timeout brevi (connessione 5 s, TLS 8 s, risposta 6 s).
#include "widget.h"
#include "archive.h"
#include "config.h"
#include "model.h"
#include "ota.h"
#include "settings.h"
#include "net.h"
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <WiFi.h>
#include <time.h>

#define W_MAX_BYTES     2000             // JSON sempre sotto i 2 KB: l'archivio lungo si accorcia
#define W_PERIOD_MS     (5 * 60000UL)    // giro normale
#define W_IDLE_MS       (10 * 60000UL)   // senza stampe e senza cambiamenti
#define W_DEBOUNCE_MS   3000UL           // dopo un evento (più cambiamenti insieme = un invio)
#define W_MIN_GAP_MS    10000UL          // mai più di un invio ogni 10 s
#define W_429_MS        (10 * 60000UL)   // "troppi messaggi" senza Retry-After

static volatile bool s_force = false;
static volatile uint32_t s_last_ok = 0;
static volatile int s_last_code = 0;
static volatile bool s_busy = false;

bool widget_busy() { return s_busy; }

void widget_send_now() { s_force = true; }

void widget_set_enabled(bool on) {
  settings_save_widget(on);
  Serial.printf("[widget] %s\n", on ? "acceso" : "spento");
  if (on) widget_send_now();
}

WidgetStatus widget_status() {
  WidgetStatus st;
  st.enabled = settings().widget;
  st.last_ok = s_last_ok;
  st.last_code = s_last_code;
  return st;
}

// ------------------------------------------------------------------ contenuto
static const char *slot_id(int i) {
  static const char *ID[SLOT_COUNT] = {"A1", "A2", "A3", "A4", "ext"};
  return i >= 0 && i < SLOT_COUNT ? ID[i] : nullptr;
}

static const char *state_str(const Model &m) {
  if (!m.have_printer_data) return "idle";
  switch (m.print.state) {
    case PS_PREPARE:
    case PS_RUNNING: return "printing";
    case PS_PAUSE: return "paused";
    case PS_FINISH: return "finished";
    case PS_FAILED: return "error";
    default: return "idle";
  }
}

static bool relevant(const Model &m, int i) {
  return (m.ams_present ? i < 4 : i == SLOT_EXT) && m.slot[i].present;
}

// Copia un nome togliendo in fondo una lettera accentata tagliata a metà: con UTF-8 non valido
// ntfy.sh trasforma il messaggio in un allegato e il widget non lo legge più.
static String clean_name(const char *s) {
  size_t n = strlen(s), i = n;
  while (i > 0 && n - i < 3 && ((uint8_t)s[i - 1] & 0xC0) == 0x80) i--;   // byte di continuazione
  if (i > 0) {
    uint8_t b = s[i - 1];
    size_t need = b >= 0xF0 ? 4 : b >= 0xE0 ? 3 : b >= 0xC0 ? 2 : 1;
    if (need > 1 && n - (i - 1) < need) n = i - 1;
  }
  String r;
  r.concat(s, n);
  return r;
}

static void put_color(JsonObject o, uint32_t rgb) {
  char c[8];
  snprintf(c, sizeof(c), "#%06lX", (unsigned long)(rgb & 0xFFFFFF));
  o["color"] = String(c);   // String: copia sicura, il buffer è temporaneo
  o["name"] = color_name(rgb);
}

// volatile = false: senza ora e sensore, per capire se è cambiato qualcosa di importante
static void build(const Model &m, JsonDocument &d, bool with_volatile) {
  d["v"] = FW_VERSION;
  if (with_volatile) d["t"] = (uint32_t)time(nullptr);
  d["ams"] = m.ams_present;
  int act = model_display_slot();
  if (act >= 0 && relevant(m, act)) d["active"] = slot_id(act);
  else d["active"] = nullptr;

  JsonArray sp = d["spools"].to<JsonArray>();
  for (int i = 0; i < SLOT_COUNT; i++) {
    if (!relevant(m, i)) continue;
    const Slot &s = m.slot[i];
    JsonObject o = sp.add<JsonObject>();
    o["slot"] = slot_id(i);
    o["type"] = String(s.type);
    put_color(o, s.color);
    if (s.known) o["grams"] = (int)lroundf(s.grams);
    else o["grams"] = nullptr;
  }

  JsonObject p = d["print"].to<JsonObject>();
  const PrintInfo &pi = m.print;
  const char *st = state_str(m);
  p["state"] = st;
  p["name"] = strcmp(st, "idle") ? clean_name(pi.file) : String();
  p["pct"] = pi.percent;
  p["left_min"] = pi.remaining_min;
  p["layer"] = pi.layer;
  p["layers"] = pi.total_layers;
  if (with_volatile) {
    p["nozzle"] = (int)lroundf(pi.nozzle);
    p["bed"] = (int)lroundf(pi.bed);
    if (m.sensor_ok && !isnan(m.temp)) {
      JsonObject r = d["room"].to<JsonObject>();
      r["temp"] = roundf(m.temp * 10) / 10.0;
      if (!isnan(m.hum)) r["hum"] = (int)lroundf(m.hum);
      else r["hum"] = nullptr;
    } else {
      d["room"] = nullptr;
    }
  }

  // Ultima stampa finita (o interrotta: ok = false)
  if (m.last.file[0]) {
    JsonObject l = d["last"].to<JsonObject>();
    l["name"] = clean_name(m.last.file);
    if (m.last.grams >= 0) l["grams"] = roundf(m.last.grams * 10) / 10.0;
    else l["grams"] = nullptr;
    if (m.last.end) l["end"] = m.last.end;
    else l["end"] = nullptr;
    l["ok"] = m.last.ok;
  } else {
    d["last"] = nullptr;
  }

  // Archivio, per ultimo: le bobine più recenti prima, finché il JSON resta sotto i 2 KB
  int n = archive_count();
  d["archive_n"] = n;   // totale, anche se la lista è accorciata
  JsonArray ar = d["archive"].to<JsonArray>();
  for (int i = n - 1; i >= 0; i--) {
    ArchEntry e;
    if (!archive_get(i, e)) continue;
    JsonObject o = ar.add<JsonObject>();
    o["type"] = String(e.type);
    put_color(o, e.color);
    o["grams"] = (int)lroundf(e.grams);
    if (measureJson(d) > W_MAX_BYTES) {
      ar.remove(ar.size() - 1);
      break;
    }
  }
}

// Impronta degli eventi che meritano un invio subito: stato della stampa, file, bobine
static uint32_t signature(const Model &m) {
  uint32_t h = 2166136261u;
  auto mix = [&h](const void *p, size_t n) {
    for (size_t i = 0; i < n; i++) h = (h ^ ((const uint8_t *)p)[i]) * 16777619u;
  };
  const char *st = state_str(m);
  mix(st, strlen(st));
  mix(m.print.file, strlen(m.print.file));
  int act = model_display_slot();
  mix(&act, sizeof(act));
  mix(&m.ams_present, sizeof(m.ams_present));
  for (int i = 0; i < SLOT_COUNT; i++) {
    const Slot &s = m.slot[i];
    mix(&s.present, sizeof(s.present));
    mix(s.type, strlen(s.type));
    mix(&s.color, sizeof(s.color));
    mix(&s.known, sizeof(s.known));
    mix(&s.initial, sizeof(s.initial));
  }
  return h;
}

// ------------------------------------------------------------------ invio
// Ritorna il codice HTTP (200 = ok) o un numero negativo se la connessione non riesce.
static int post(const String &body, uint32_t &retry_after_s) {
  retry_after_s = 0;
  NetworkClientSecure client;
  client.useBuiltinCACertBundle();
  client.setHandshakeTimeout(8);
  HTTPClient http;
  http.setConnectTimeout(5000);
  http.setTimeout(6000);
  http.setReuse(false);
  http.setUserAgent("Iris/" FW_VERSION);
  String url = "https://ntfy.sh/" + settings().ntfy_topic;
  if (!http.begin(client, url)) return -100;
  http.addHeader("Content-Type", "application/json");
  http.addHeader("X-Priority", "1");   // minima: chi segue il canale nell'app ntfy non viene disturbato
  const char *keep[] = {"Retry-After"};
  http.collectHeaders(keep, 1);
  int code = http.POST(body);
  if (code == 429) retry_after_s = http.header("Retry-After").toInt();
  http.end();
  return code;
}

static void widget_task(void *) {
  bool have_sig = false, pending = false;
  uint32_t last_sig = 0, earliest = 0, last_cycle = 0, last_ok_ms = 0;
  String last_content;
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(1000));
    if (!settings().widget) {   // spento: al prossimo "acceso" si riparte da zero
      have_sig = pending = false;
      earliest = millis();
      last_content = "";
      s_force = false;
      continue;
    }
    OtaPhase op = ota_status().phase;
    if (WiFi.status() != WL_CONNECTED || !net_time_synced() || op == OTA_CHECKING || op == OTA_DOWNLOADING || op == OTA_DONE || ota_pause_requested()) continue;

    Model m;
    model_lock();
    m = model();
    uint32_t sig = signature(m);
    model_unlock();
    uint32_t now = millis();
    // Attesa mai oltre 1 ora: copre anche un "earliest" vecchio di settimane (millis riparte)
    if ((int32_t)(earliest - now) > 3600000) earliest = now;

    if (s_force) {
      s_force = false;
      pending = true;
    }
    if (!have_sig) {
      have_sig = true;
      last_sig = sig;
      pending = true;   // appena acceso (o Wi-Fi tornato dopo l'avvio): primo invio
    } else if (sig != last_sig) {
      last_sig = sig;
      pending = true;
      if ((int32_t)(earliest - (now + W_DEBOUNCE_MS)) < 0) earliest = now + W_DEBOUNCE_MS;
    }

    JsonDocument cd;
    model_lock();
    build(m, cd, false);
    model_unlock();
    String content;
    serializeJson(cd, content);

    if (!pending && now - last_cycle >= W_PERIOD_MS) {
      last_cycle = now;
      bool printing = m.print.state == PS_RUNNING || m.print.state == PS_PREPARE || m.print.state == PS_PAUSE;
      if (printing || content != last_content || !last_ok_ms || now - last_ok_ms >= W_IDLE_MS) pending = true;
    }
    if (!pending || (int32_t)(now - earliest) < 0) continue;

    JsonDocument d;
    model_lock();
    build(m, d, true);
    model_unlock();
    String body;
    serializeJson(d, body);

    pending = false;
    last_cycle = now;   // il prossimo giro è 5 minuti dopo questo invio
    uint32_t ra = 0;
    s_busy = true;
    bool paused = ota_pause_requested();
    int code = paused ? -101 : post(body, ra);
    s_busy = false;
    if (paused) {   // aggiornamento appena partito: si invia dopo
      pending = true;
      continue;
    }
    s_last_code = code;
    if (code == 200) {
      last_content = content;
      last_ok_ms = millis();
      s_last_ok = (uint32_t)time(nullptr);
      earliest = millis() + W_MIN_GAP_MS;
      Serial.printf("[widget] inviato (%u byte)\n", body.length());
    } else if (code == 429) {
      last_content = "";
      earliest = millis() + (ra ? constrain(ra, 60u, 3600u) * 1000UL : W_429_MS);
      Serial.printf("[widget] ntfy.sh: troppi messaggi, riprovo tra %lu s\n",
                    (unsigned long)((earliest - millis()) / 1000));
    } else {
      last_content = "";   // al prossimo giro si riprova anche se non è cambiato niente
      earliest = millis() + W_MIN_GAP_MS;
      Serial.printf("[widget] invio non riuscito (%d), riprovo al prossimo giro\n", code);
    }
  }
}

void widget_start() {
  xTaskCreatePinnedToCore(widget_task, "widget", 12288, nullptr, 1, nullptr, 0);
}
