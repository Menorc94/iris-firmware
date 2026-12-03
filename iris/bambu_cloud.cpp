#include "bambu_cloud.h"
#include "certs.h"
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include "i18n.h"

// Messaggi d'errore tradotti (finiscono sulla pagina del telefono)
static String fmt_int(int id, int v) {
  char b[160];
  snprintf(b, sizeof(b), T(id), v);
  return String(b);
}
static String fmt_str(int id, const String &s) {
  char b[300];
  snprintf(b, sizeof(b), T(id), s.c_str());
  return String(b);
}
static String api_base(const String &region) {
  return region == "china" ? "https://api.bambulab.cn" : "https://api.bambulab.com";
}
static String web_base(const String &region) {
  return region == "china" ? "https://bambulab.cn" : "https://bambulab.com";
}
const char *bambu_mqtt_host(const String &region) {
  return region == "china" ? "cn.mqtt.bambulab.com" : "us.mqtt.bambulab.com";
}

// Richiesta HTTPS. Restituisce il codice HTTP (o <0 per errore di rete).
static int request(const char *method, const String &url, const String &body, const String &token,
                   String &resp, String *set_cookie = nullptr) {
  NetworkClientSecure client;
  client.setCACert(BAMBU_CA_CERTS);
  client.setHandshakeTimeout(20);
  HTTPClient http;
  http.setTimeout(15000);
  if (!http.begin(client, url)) return -1;
  // Provato il 2026-11-27: Cloudflare blocca lo User-Agent predefinito "ESP32HTTPClient"
  // e anche le richieste GET con gli header X-BBL-*; passa con il solo User-Agent qui sotto.
  // Attenzione: addHeader("User-Agent") viene ignorato da HTTPClient, serve setUserAgent().
  http.setUserAgent("bambu_network_agent/01.09.05.01");
  http.addHeader("Content-Type", "application/json");
  if (token.length()) http.addHeader("Authorization", "Bearer " + token);
  if (set_cookie) http.collectAllHeaders();   // più righe Set-Cookie: servono tutte

  int code = strcmp(method, "POST") == 0 ? http.POST(body) : http.GET();
  if (code > 0) resp = http.getString();
  if (set_cookie) {
    set_cookie->clear();
    for (int i = 0; i < http.headers(); i++)
      if (http.headerName(i).equalsIgnoreCase("Set-Cookie")) *set_cookie += http.header(i) + "; ";
  }
  http.end();
  Serial.printf("[cloud] %s %s -> %d\n", method, url.c_str(), code);
  return code;
}

static String error_text(int code, const String &resp) {
  JsonDocument d;
  if (deserializeJson(d, resp) == DeserializationError::Ok) {
    const char *e = d["error"] | d["message"] | (const char *)nullptr;
    if (e && *e) return String(e) + " (HTTP " + code + ")";
  }
  String low = resp;
  low.toLowerCase();
  if (code == 403 && (low.indexOf("cloudflare") >= 0 || low.indexOf("<html") >= 0))
    return T(S_C_CLOUDFLARE);
  if (code < 0) return fmt_int(S_C_NETWORK_FMT, code);
  return fmt_int(S_C_HTTP_FMT, code);
}

static LoginResult parse_login(int code, const String &resp, LoginState &st) {
  if (code != 200) {
    st.error = error_text(code, resp);
    return LOGIN_ERROR;
  }
  JsonDocument d;
  if (deserializeJson(d, resp)) {
    st.error = T(S_C_BAD_RESPONSE);
    return LOGIN_ERROR;
  }
  String token = d["accessToken"] | "";
  String type = d["loginType"] | "";
  if (token.length()) {
    st.token = token;
    return LOGIN_OK;
  }
  if (type == "verifyCode") return LOGIN_NEED_EMAIL_CODE;
  if (type == "tfa") {
    st.tfa_key = d["tfaKey"] | "";
    return LOGIN_NEED_TFA;
  }
  st.error = fmt_str(S_C_LOGIN_FMT, type);
  return LOGIN_ERROR;
}

LoginResult bambu_login(const String &region, const String &email, const String &password, LoginState &st,
                        bool send_code) {
  JsonDocument b;
  b["account"] = email;
  b["password"] = password;
  b["apiError"] = "";
  String body, resp;
  serializeJson(b, body);
  int code = request("POST", api_base(region) + "/v1/user-service/user/login", body, "", resp);
  LoginResult r = parse_login(code, resp, st);
  if (r == LOGIN_NEED_EMAIL_CODE && send_code) {
    // Chiede a Bambu di inviare il codice via email
    JsonDocument c;
    c["email"] = email;
    c["type"] = "codeLogin";
    String cb, cr;
    serializeJson(c, cb);
    int cc = request("POST", api_base(region) + "/v1/user-service/user/sendemail/code", cb, "", cr);
    if (cc != 200) {
      st.error = fmt_str(S_C_SEND_CODE_FMT, error_text(cc, cr));
      return LOGIN_ERROR;
    }
  }
  return r;
}

LoginResult bambu_login_code(const String &region, const String &email, const String &code, LoginState &st) {
  JsonDocument b;
  b["account"] = email;
  b["code"] = code;
  String body, resp;
  serializeJson(b, body);
  int c = request("POST", api_base(region) + "/v1/user-service/user/login", body, "", resp);
  return parse_login(c, resp, st);
}

LoginResult bambu_login_tfa(const String &region, const String &code, LoginState &st) {
  JsonDocument b;
  b["tfaKey"] = st.tfa_key;
  b["tfaCode"] = code;
  String body, resp, cookie;
  serializeJson(b, body);
  // Nota: a novembre 2026 questo indirizzo è protetto dalla verifica anti-bot del sito
  // (risponde 403 a qualunque client che non sia un browser). Si tenta comunque, e in caso
  // di errore la pagina di configurazione propone il token come alternativa.
  int c = request("POST", web_base(region) + "/api/sign-in/tfa", body, "", resp, &cookie);
  if (c != 200) {
    st.error = fmt_str(S_C_TFA_FMT, error_text(c, resp));
    return LOGIN_ERROR;
  }
  int i = cookie.indexOf("token=");
  if (i >= 0) {
    int e = cookie.indexOf(';', i);
    st.token = cookie.substring(i + 6, e < 0 ? cookie.length() : e);
    return LOGIN_OK;
  }
  // Alcune versioni restituiscono il token nel corpo
  JsonDocument d;
  if (!deserializeJson(d, resp)) {
    String t = d["accessToken"] | d["token"] | "";
    if (t.length()) {
      st.token = t;
      return LOGIN_OK;
    }
  }
  st.error = T(S_C_NO_TOKEN);
  return LOGIN_ERROR;
}

bool bambu_get_uid(const String &region, const String &token, String &uid, String &err) {
  String resp;
  int c = request("GET", api_base(region) + "/v1/design-user-service/my/preference", "", token, resp);
  if (c != 200) {
    err = error_text(c, resp);
    return false;
  }
  JsonDocument d;
  if (deserializeJson(d, resp)) {
    err = T(S_C_BAD_RESPONSE);
    return false;
  }
  if (d["uid"].is<const char *>()) uid = d["uid"].as<const char *>();
  else uid = String((unsigned long long)d["uid"].as<unsigned long long>());
  if (uid.length() == 0 || uid == "0") {
    err = T(S_C_NO_UID);
    return false;
  }
  return true;
}

bool bambu_list_printers(const String &region, const String &token, JsonDocument &out, String &err) {
  String resp;
  int c = request("GET", api_base(region) + "/v1/iot-service/api/user/bind", "", token, resp);
  if (c != 200) {
    err = error_text(c, resp);
    return false;
  }
  JsonDocument filter;
  filter["devices"][0]["dev_id"] = true;
  filter["devices"][0]["name"] = true;
  filter["devices"][0]["online"] = true;
  filter["devices"][0]["dev_product_name"] = true;
  filter["devices"][0]["dev_model_name"] = true;
  JsonDocument d;
  if (deserializeJson(d, resp, DeserializationOption::Filter(filter))) {
    err = T(S_C_BAD_RESPONSE);
    return false;
  }
  out.set(d["devices"]);
  return true;
}

bool bambu_latest_task(const String &region, const String &token, const String &serial, bool ams_present,
                       int active_slot, String &task_id, float w[SLOT_COUNT]) {
  String resp;
  int c = request("GET", api_base(region) + "/v1/user-service/my/tasks?deviceId=" + serial + "&limit=1", "", token, resp);
  if (c != 200) return false;

  JsonDocument filter;
  filter["hits"][0]["id"] = true;
  filter["hits"][0]["deviceId"] = true;
  filter["hits"][0]["weight"] = true;
  filter["hits"][0]["amsDetailMapping"][0]["ams"] = true;
  filter["hits"][0]["amsDetailMapping"][0]["weight"] = true;
  JsonDocument d;
  if (deserializeJson(d, resp, DeserializationOption::Filter(filter))) return false;
  JsonObject hit = d["hits"][0];
  if (hit.isNull()) return false;
  const char *dev = hit["deviceId"] | "";
  if (serial != dev) return false;

  if (hit["id"].is<const char *>()) task_id = hit["id"].as<const char *>();
  else task_id = String((unsigned long long)hit["id"].as<unsigned long long>());

  for (int i = 0; i < SLOT_COUNT; i++) w[i] = 0;
  int fallback = ams_present ? (active_slot >= 0 ? active_slot : 0) : SLOT_EXT;
  float total = hit["weight"] | 0.0f;
  float mapped = 0;
  for (JsonObject m : hit["amsDetailMapping"].as<JsonArray>()) {
    int ams = m["ams"] | -1;
    float g = m["weight"] | 0.0f;
    int slot = (ams_present && ams >= 0 && ams < 4) ? ams : (ams_present ? fallback : SLOT_EXT);
    w[slot] += g;
    mapped += g;
  }
  if (mapped < 0.01f) w[fallback] = total;   // nessun dettaglio per slot: tutto sulla bobina attiva
  Serial.printf("[cloud] ultima stampa %s: %.1f g\n", task_id.c_str(), total);
  return total > 0 || mapped > 0;
}
