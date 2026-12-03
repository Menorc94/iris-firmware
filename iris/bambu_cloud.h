#pragma once
// API HTTPS del cloud Bambu Lab: solo login e letture (nessun comando alla stampante).
#include <Arduino.h>
#include <ArduinoJson.h>
#include "model.h"

enum LoginResult { LOGIN_OK, LOGIN_NEED_EMAIL_CODE, LOGIN_NEED_TFA, LOGIN_ERROR };

struct LoginState {
  String token;
  String tfa_key;    // per la verifica a due fattori (app di autenticazione)
  String error;      // messaggio leggibile in caso di errore
};

const char *bambu_mqtt_host(const String &region);

// Login con email e password. Se serve un codice:
//  - LOGIN_NEED_EMAIL_CODE: il codice è già stato richiesto e arriva via email
//  - LOGIN_NEED_TFA: serve il codice dell'app di autenticazione
// send_code: solo la pagina di configurazione lo mette a true. Un rinnovo automatico in
// background non deve mai far arrivare email con codici che nessuno ha chiesto.
LoginResult bambu_login(const String &region, const String &email, const String &password, LoginState &st,
                        bool send_code = true);
LoginResult bambu_login_code(const String &region, const String &email, const String &code, LoginState &st);
LoginResult bambu_login_tfa(const String &region, const String &code, LoginState &st);

// uid dell'account (serve come username MQTT "u_<uid>")
bool bambu_get_uid(const String &region, const String &token, String &uid, String &err);

// Elenco stampanti dell'account: [{"dev_id","name","online","dev_product_name"}]
bool bambu_list_printers(const String &region, const String &token, JsonDocument &out, String &err);

// Ultima stampa della stampante dalla cronologia cloud: id e grammi per slot.
// ams_present serve a decidere dove attribuire i grammi.
bool bambu_latest_task(const String &region, const String &token, const String &serial, bool ams_present,
                       int active_slot, String &task_id, float w[SLOT_COUNT]);
