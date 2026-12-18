// Impostazioni in NVS, salvate in modo sicuro.
//
// Tutta la configurazione è un unico blocco (JSON) con numero di sequenza e CRC, in due copie
// alternate: "cfg_a" e "cfg_b". Il salvataggio scrive la copia NUOVA nell'altro posto e cancella
// la vecchia solo dopo che la scrittura è andata a buon fine: se manca la corrente a metà resta
// valida la copia precedente. In lettura vince la copia valida (CRC giusto) più recente.
// Una configurazione rovinata o con dati senza senso viene scartata: Iris riparte dalla
// configurazione dal telefono invece di bloccarsi.
#include "settings.h"
#include "config.h"
#include <ArduinoJson.h>
#include <Preferences.h>
#include <esp_rom_crc.h>
#include <time.h>
#include <bootloader_random.h>
#include <esp_random.h>

static Settings s_cfg;
static SemaphoreHandle_t s_mx = xSemaphoreCreateMutex();
static uint32_t s_seq = 0;            // sequenza della copia attuale
static const char *s_slot = nullptr;  // "cfg_a" / "cfg_b" / nullptr (nessuna)
static bool s_was_invalid = false;

Settings &settings() { return s_cfg; }
bool settings_was_invalid() { return s_was_invalid; }

struct BlobHead {
  uint32_t magic, seq, crc, len;
};
static const uint32_t MAGIC = 0x49524953;   // "IRIS"

static void to_json(const Settings &s, JsonDocument &d) {
  d["ssid"] = s.wifi_ssid;
  d["wpass"] = s.wifi_pass;
  d["email"] = s.email;
  d["bpass"] = s.password;
  d["region"] = s.region;
  d["token"] = s.token;
  d["uid"] = s.uid;
  d["ttime"] = s.token_time;
  d["serial"] = s.serial;
  d["pname"] = s.printer_name;
  d["bright"] = s.brightness;
  d["lang"] = s.lang;
  d["ntfy"] = s.ntfy_topic;
  d["widget"] = s.widget;
}

static void from_json(Settings &s, JsonDocument &d) {
  s.wifi_ssid = d["ssid"] | "";
  s.wifi_pass = d["wpass"] | "";
  s.email = d["email"] | "";
  s.password = d["bpass"] | "";
  s.region = d["region"] | "global";
  s.token = d["token"] | "";
  s.uid = d["uid"] | "";
  s.token_time = d["ttime"] | 0u;
  s.serial = d["serial"] | "";
  s.printer_name = d["pname"] | "";
  s.brightness = d["bright"] | CFG_DEFAULT_BRIGHTNESS;
  s.lang = d["lang"] | "";
  s.ntfy_topic = d["ntfy"] | "";
  s.widget = d["widget"] | false;
}

// Legge una copia: true se intera e con CRC giusto
static bool read_slot(Preferences &p, const char *key, Settings &out, uint32_t &seq) {
  size_t n = p.getBytesLength(key);
  if (n < sizeof(BlobHead) || n > 8192) return false;
  uint8_t *buf = (uint8_t *)malloc(n + 1);
  if (!buf) return false;
  bool ok = false;
  if (p.getBytes(key, buf, n) == n) {
    BlobHead h;
    memcpy(&h, buf, sizeof(h));
    const uint8_t *body = buf + sizeof(h);
    if (h.magic == MAGIC && h.len == n - sizeof(h) && esp_rom_crc32_le(0, body, h.len) == h.crc) {
      JsonDocument d;
      if (!deserializeJson(d, (const char *)body, h.len)) {
        from_json(out, d);
        seq = h.seq;
        ok = true;
      }
    }
  }
  free(buf);
  return ok;
}

// Configurazione sensata? (lunghezze, caratteri, regione, dati coerenti)
static bool printable(const String &s, size_t max) {
  if (s.length() > max) return false;
  for (size_t i = 0; i < s.length(); i++)
    if ((uint8_t)s[i] < 0x20) return false;
  return true;
}

static bool valid(const Settings &s) {
  if (!printable(s.wifi_ssid, 32) || s.wifi_pass.length() > 64) return false;
  if (s.wifi_pass.length() > 0 && s.wifi_pass.length() < 8) return false;   // WPA: almeno 8
  if (s.region != "global" && s.region != "china") return false;
  if (s.lang.length() && s.lang != "it" && s.lang != "en") return false;
  if (!printable(s.email, 128) || s.password.length() > 128 || !printable(s.token, 4000)) return false;
  if (!printable(s.uid, 32) || !printable(s.printer_name, 64) || s.serial.length() > 24) return false;
  for (size_t i = 0; i < s.serial.length(); i++)
    if (!isalnum((unsigned char)s.serial[i])) return false;
  // Dati della stampante senza Wi-Fi: non può essere una configurazione completa
  if (!s.wifi_ssid.length() && (s.serial.length() || s.token.length() || s.email.length())) return false;
  return true;
}

// Formato vecchio (una chiave per campo): letto una volta e poi convertito
static bool read_legacy(Preferences &p, Settings &s) {
  if (!p.isKey("ssid")) return false;
  s.wifi_ssid = p.getString("ssid", "");
  s.wifi_pass = p.getString("wpass", "");
  s.email = p.getString("email", "");
  s.password = p.getString("bpass", "");
  s.region = p.getString("region", "global");
  s.token = p.getString("token", "");
  s.uid = p.getString("uid", "");
  s.token_time = p.getUInt("ttime", 0);
  s.serial = p.getString("serial", "");
  s.printer_name = p.getString("pname", "");
  s.brightness = p.getUChar("bright", CFG_DEFAULT_BRIGHTNESS);
  return true;
}

// Canale ntfy.sh del widget: "iris-" + 20 caratteri [a-z0-9] (~103 bit). Chi lo conosce legge
// lo stato, per questo è lungo e casuale. Il generatore hardware ha rumore vero solo con la radio
// accesa: qui (prima del Wi-Fi) si accende per un attimo la sorgente usata dal bootloader.
static bool topic_ok(const String &t) {
  if (t.length() != 25 || !t.startsWith("iris-")) return false;
  for (size_t i = 5; i < t.length(); i++)
    if (!islower((unsigned char)t[i]) && !isdigit((unsigned char)t[i])) return false;
  return true;
}

static String new_topic() {
  static const char AL[] = "abcdefghijklmnopqrstuvwxyz0123456789";
  bootloader_random_enable();
  String t = "iris-";
  while (t.length() < 25) {
    uint32_t v = esp_random() & 0xFF;
    if (v < 252) t += AL[v % 36];   // 252 = 7 x 36: nessun carattere più probabile degli altri
  }
  bootloader_random_disable();
  return t;
}

// Primo avvio o dopo un ripristino (configurazione cancellata): crea il canale e lo salva
static void ensure_topic() {
  if (topic_ok(s_cfg.ntfy_topic)) return;
  s_cfg.ntfy_topic = new_topic();
  Serial.println("[config] nuovo canale del widget");
  settings_save();
}

void settings_load() {
  s_cfg = Settings();
  s_slot = nullptr;
  s_seq = 0;
  Settings a, b, legacy;
  uint32_t sa = 0, sb = 0;
  bool ha = false, hb = false, hl = false, any_data = false;
  Preferences p;
  if (p.begin("cfg", true)) {   // fallisce se non c'è ancora niente: primo avvio
    ha = read_slot(p, "cfg_a", a, sa);
    hb = read_slot(p, "cfg_b", b, sb);
    hl = !ha && !hb && read_legacy(p, legacy);
    any_data = p.isKey("cfg_a") || p.isKey("cfg_b") || p.isKey("ssid");
    p.end();
  }
  if (ha && (!hb || sa >= sb)) {
    s_cfg = a;
    s_seq = sa;
    s_slot = "cfg_a";
  } else if (hb) {
    s_cfg = b;
    s_seq = sb;
    s_slot = "cfg_b";
  } else if (hl) {
    s_cfg = legacy;
  }

  if (any_data && !ha && !hb && !hl) {
    Serial.println("[config] configurazione rovinata: si riparte dalla configurazione dal telefono");
    s_was_invalid = true;
  } else if (!valid(s_cfg)) {
    Serial.println("[config] configurazione non valida: si riparte dalla configurazione dal telefono");
    s_was_invalid = true;
  }
  if (s_was_invalid) {
    uint8_t bright = s_cfg.brightness;
    settings_reset();
    s_cfg.brightness = bright ? bright : CFG_DEFAULT_BRIGHTNESS;
    ensure_topic();
    return;
  }
  if (hl) {   // converte il formato vecchio una volta sola
    Serial.println("[config] conversione al salvataggio sicuro");
    settings_save();
  }
  if (s_cfg.brightness < 13) s_cfg.brightness = CFG_DEFAULT_BRIGHTNESS;   // schermo mai al buio
  ensure_topic();
}

void settings_save() {
  xSemaphoreTake(s_mx, portMAX_DELAY);
  JsonDocument d;
  to_json(s_cfg, d);
  String body;
  serializeJson(d, body);
  BlobHead h = {MAGIC, s_seq + 1, esp_rom_crc32_le(0, (const uint8_t *)body.c_str(), body.length()),
                (uint32_t)body.length()};
  size_t n = sizeof(h) + body.length();
  uint8_t *buf = (uint8_t *)malloc(n);
  if (buf) {
    memcpy(buf, &h, sizeof(h));
    memcpy(buf + sizeof(h), body.c_str(), body.length());
    const char *dst = (s_slot && !strcmp(s_slot, "cfg_a")) ? "cfg_b" : "cfg_a";
    Preferences p;
    if (p.begin("cfg", false)) {
      // 1) copia nuova nell'altro posto; 2) controllo; 3) solo allora via la vecchia
      bool ok = p.putBytes(dst, buf, n) == n;
      if (ok) {
        Settings check;
        uint32_t seq = 0;
        ok = read_slot(p, dst, check, seq) && seq == h.seq;
      }
      if (ok) {
        const char *old = s_slot ? s_slot : nullptr;
        s_slot = dst;
        s_seq = h.seq;
        if (old) p.remove(old);
        for (const char *k : {"ssid", "wpass", "email", "bpass", "region", "token", "uid", "ttime", "serial",
                              "pname", "bright"})
          if (p.isKey(k)) p.remove(k);   // resti del formato vecchio
      } else {
        Serial.println("[config] salvataggio non riuscito: resta la copia precedente");
      }
      p.end();
    }
    free(buf);
  }
  xSemaphoreGive(s_mx);
}

void settings_save_brightness(uint8_t b) {
  s_cfg.brightness = b;
  settings_save();
}

void settings_save_widget(bool on) {
  if (s_cfg.widget == on) return;
  s_cfg.widget = on;
  settings_save();
}

void settings_save_token(const String &token, const String &uid) {
  s_cfg.token = token;
  s_cfg.uid = uid;
  s_cfg.token_time = (uint32_t)time(nullptr);
  settings_save();
}

void settings_clear_token() { settings_save_token("", s_cfg.uid); }

void settings_reset() {
  xSemaphoreTake(s_mx, portMAX_DELAY);
  Preferences p;
  if (p.begin("cfg", false)) {
    p.clear();
    p.end();
  }
  s_cfg = Settings();
  s_slot = nullptr;
  s_seq = 0;
  xSemaphoreGive(s_mx);
}

bool settings_has_wifi() { return s_cfg.wifi_ssid.length() > 0; }
// Stampante scelta + modo di accedere (email/password oppure token incollato)
bool settings_has_printer() {
  return s_cfg.serial.length() > 0 && (s_cfg.password.length() > 0 || s_cfg.token.length() > 0);
}
