#pragma once
// Impostazioni dell'utente salvate in NVS (si inseriscono dal telefono), in due copie con CRC.
#include <Arduino.h>

struct Settings {
  String wifi_ssid, wifi_pass;
  String email, password;     // account Bambu (serve per rinnovare l'accesso)
  String region = "global";   // "global" oppure "china"
  String token, uid;          // accesso cloud
  uint32_t token_time = 0;    // epoch di emissione del token
  String serial, printer_name;
  uint8_t brightness = 255;
  String lang;                // "it" / "en"; vuota = non ancora scelta (italiano)
};

Settings &settings();
void settings_load();          // se la configurazione è rovinata la cancella (vedi settings_was_invalid)
bool settings_was_invalid();
void settings_save();
void settings_save_brightness(uint8_t b);
void settings_save_token(const String &token, const String &uid);
void settings_clear_token();
void settings_reset();        // cancella Wi-Fi, account e stampante

bool settings_has_wifi();
bool settings_has_printer();  // account + stampante scelti
