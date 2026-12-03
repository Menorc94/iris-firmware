#include "bambu_mqtt.h"
#include "bambu_cloud.h"
#include "certs.h"
#include "config.h"
#include "model.h"
#include <ArduinoJson.h>
#include <NetworkClientSecure.h>
#include <PubSubClient.h>

static NetworkClientSecure s_tls;
static PubSubClient s_mqtt(s_tls);
static String s_serial;
static uint32_t s_last_msg = 0;

static PrintState parse_state(const char *s) {
  if (!strcmp(s, "IDLE")) return PS_IDLE;
  if (!strcmp(s, "PREPARE") || !strcmp(s, "SLICING")) return PS_PREPARE;
  if (!strcmp(s, "RUNNING")) return PS_RUNNING;
  if (!strcmp(s, "PAUSE")) return PS_PAUSE;
  if (!strcmp(s, "FINISH")) return PS_FINISH;
  if (!strcmp(s, "FAILED")) return PS_FAILED;
  return PS_UNKNOWN;
}

// "FF0000FF" (RRGGBBAA) -> 0xFF0000
static uint32_t parse_color(const char *s) {
  if (!s || strlen(s) < 6) return 0;
  char buf[7];
  memcpy(buf, s, 6);
  buf[6] = 0;
  return strtoul(buf, nullptr, 16);
}

static const char *str_or_num(JsonVariantConst v, char *buf, size_t n) {
  if (v.is<const char *>()) return v.as<const char *>();
  if (v.is<long long>()) {
    snprintf(buf, n, "%lld", v.as<long long>());
    return buf;
  }
  return nullptr;
}

static void handle_tray(int slot, JsonObjectConst tray, int exist_bit) {
  Model &m = model();
  bool has_type = tray["tray_type"].is<const char *>();
  bool present = exist_bit >= 0 ? exist_bit : has_type && strlen(tray["tray_type"] | "") > 0;
  if (present && !has_type) {
    // aggiornamento parziale: tipo e colore invariati
    model_update_slot(slot, true, m.slot[slot].type, m.slot[slot].color);
    return;
  }
  model_update_slot(slot, present, tray["tray_type"] | "", parse_color(tray["tray_color"] | ""));
}

static void handle_report(JsonObjectConst p) {
  model_lock();
  Model &m = model();
  PrintInfo &pi = m.print;
  PrintState old_state = pi.state;
  char nb[24];

  if (p["gcode_state"].is<const char *>()) pi.state = parse_state(p["gcode_state"]);
  if (p["mc_percent"].is<int>()) pi.percent = p["mc_percent"];
  if (p["mc_remaining_time"].is<int>()) pi.remaining_min = p["mc_remaining_time"];
  if (p["layer_num"].is<int>()) pi.layer = p["layer_num"];
  if (p["total_layer_num"].is<int>()) pi.total_layers = p["total_layer_num"];
  if (p["nozzle_temper"].is<float>()) pi.nozzle = p["nozzle_temper"];
  if (p["nozzle_target_temper"].is<float>()) pi.nozzle_target = p["nozzle_target_temper"];
  if (p["bed_temper"].is<float>()) pi.bed = p["bed_temper"];
  if (p["bed_target_temper"].is<float>()) pi.bed_target = p["bed_target_temper"];
  if (p["subtask_name"].is<const char *>()) strlcpy(pi.file, p["subtask_name"], sizeof(pi.file));
  else if (p["gcode_file"].is<const char *>() && !pi.file[0]) strlcpy(pi.file, p["gcode_file"], sizeof(pi.file));
  const char *tid = str_or_num(p["task_id"], nb, sizeof(nb));
  if (tid && strcmp(tid, "0") != 0 && tid[0]) strlcpy(pi.task_id, tid, sizeof(pi.task_id));
  m.have_printer_data = true;

  // --- AMS
  if (p["ams"].is<JsonObjectConst>()) {
    JsonObjectConst ams = p["ams"];
    bool present = m.ams_present;
    if (ams["ams_exist_bits"].is<const char *>()) present = strtoul(ams["ams_exist_bits"], nullptr, 16) != 0;
    else if (ams["ams"].is<JsonArrayConst>()) present = ams["ams"].size() > 0;
    model_set_ams_present(present);

    long exist = -1;
    if (ams["tray_exist_bits"].is<const char *>()) exist = strtol(ams["tray_exist_bits"], nullptr, 16);

    if (present && ams["ams"].is<JsonArrayConst>()) {
      for (JsonObjectConst unit : ams["ams"].as<JsonArrayConst>()) {
        int uid = atoi(unit["id"] | "0");
        if (uid != 0) continue;   // A1: un solo AMS lite
        for (JsonObjectConst tray : unit["tray"].as<JsonArrayConst>()) {
          int t = atoi(tray["id"] | "0");
          if (t < 0 || t > 3) continue;
          handle_tray(t, tray, exist >= 0 ? (int)((exist >> t) & 1) : -1);
        }
      }
    }
    if (ams["tray_now"].is<const char *>()) {
      int now = atoi(ams["tray_now"]);
      if (now >= 0 && now < 4) m.active_slot = now;
      else if (now == 254) m.active_slot = SLOT_EXT;
    }
  }

  // --- Bobina esterna
  JsonObjectConst vt;
  if (p["vt_tray"].is<JsonObjectConst>()) vt = p["vt_tray"];
  else if (p["vir_slot"].is<JsonArrayConst>()) vt = p["vir_slot"][0];
  if (!vt.isNull()) handle_tray(SLOT_EXT, vt, -1);
  if (!m.ams_present) m.active_slot = SLOT_EXT;

  if (pi.state != old_state) model_print_state_changed(old_state, pi.state);
  model_update_print_progress();
  model_touch();
  model_unlock();
}

static void on_message(char *topic, byte *payload, unsigned int len) {
  s_last_msg = millis();
  JsonDocument filter;
  JsonObject f = filter["print"].to<JsonObject>();
  for (const char *k : {"gcode_state", "mc_percent", "mc_remaining_time", "layer_num", "total_layer_num",
                        "nozzle_temper", "nozzle_target_temper", "bed_temper", "bed_target_temper",
                        "subtask_name", "gcode_file", "task_id"})
    f[k] = true;
  f["ams"]["ams_exist_bits"] = true;
  f["ams"]["tray_exist_bits"] = true;
  f["ams"]["tray_now"] = true;
  f["ams"]["ams"][0]["id"] = true;
  f["ams"]["ams"][0]["tray"][0]["id"] = true;
  f["ams"]["ams"][0]["tray"][0]["tray_type"] = true;
  f["ams"]["ams"][0]["tray"][0]["tray_color"] = true;
  f["vt_tray"]["tray_type"] = true;
  f["vt_tray"]["tray_color"] = true;
  f["vir_slot"][0]["tray_type"] = true;
  f["vir_slot"][0]["tray_color"] = true;

  JsonDocument doc;
  DeserializationError e = deserializeJson(doc, payload, len, DeserializationOption::Filter(filter));
  if (e) {
    Serial.printf("[mqtt] JSON non valido (%u byte): %s\n", len, e.c_str());
    return;
  }
  if (doc["print"].is<JsonObject>()) handle_report(doc["print"]);
}

void bambu_mqtt_init() {
  s_tls.setCACert(BAMBU_CA_CERTS);
  s_tls.setHandshakeTimeout(20);   // mai attese infinite se il cloud non risponde
  s_mqtt.setBufferSize(32768);   // i report completi superano i 10 KB
  s_mqtt.setKeepAlive(60);
  s_mqtt.setSocketTimeout(15);
  s_mqtt.setCallback(on_message);
}

MqttResult bambu_mqtt_connect(const String &region, const String &uid, const String &token, const String &serial) {
  s_serial = serial;
  s_mqtt.setServer(bambu_mqtt_host(region), 8883);
  String client_id = "iris-" + String((uint32_t)ESP.getEfuseMac(), HEX) + "-" + String(esp_random() & 0xFFFF, HEX);
  String user = "u_" + uid;
  Serial.printf("[mqtt] connessione a %s come %s\n", bambu_mqtt_host(region), user.c_str());
  if (!s_mqtt.connect(client_id.c_str(), user.c_str(), token.c_str())) {
    int st = s_mqtt.state();
    Serial.printf("[mqtt] connessione fallita, stato %d\n", st);
    return (st == MQTT_CONNECT_BAD_CREDENTIALS || st == MQTT_CONNECT_UNAUTHORIZED) ? MQTT_AUTH_FAILED : MQTT_NET_FAILED;
  }
  String topic = "device/" + serial + "/report";
  s_mqtt.subscribe(topic.c_str());
  Serial.printf("[mqtt] iscritto a %s\n", topic.c_str());
#if CFG_BAMBU_PUSHALL
  String req = "device/" + serial + "/request";
  s_mqtt.publish(req.c_str(), "{\"pushing\":{\"sequence_id\":\"0\",\"command\":\"pushall\",\"version\":1,\"push_target\":1}}");
#endif
  return MQTT_OK;
}

bool bambu_mqtt_connected() { return s_mqtt.connected(); }
void bambu_mqtt_loop() { s_mqtt.loop(); }
void bambu_mqtt_disconnect() { s_mqtt.disconnect(); }
uint32_t bambu_mqtt_last_msg_ms() { return s_last_msg; }
