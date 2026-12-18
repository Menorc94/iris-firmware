#pragma once
// =====================================================================
//  CONFIGURAZIONE TECNICA DI IRIS
//
//  Wi-Fi, account Bambu e stampante NON si impostano qui: al primo avvio
//  lo schermo crea l'hotspot "Iris" e si configurano dal telefono
//  (vedi LEGGIMI.md). Qui ci sono solo opzioni che di solito non si toccano.
// =====================================================================

// --- Hotspot di configurazione
#define CFG_AP_SSID            "Iris"
#define CFG_WIFI_TIMEOUT_S     40      // se il Wi-Fi salvato non risponde entro N s, apre l'hotspot

// --- Ora
#define CFG_TIMEZONE           "CET-1CEST,M3.5.0,M10.5.0/3"   // Italia, con ora legale
#define CFG_NTP1               "pool.ntp.org"
#define CFG_NTP2               "time.google.com"

// --- Bobine
#define CFG_DEFAULT_SPOOL_G    1000    // capacità nominale proposta per una bobina nuova
// Capacità nominali tra cui scegliere (anelli e barre sono in proporzione a queste, non al peso inserito)
#define CFG_CAPACITIES         {250, 500, 750, 1000, 2000, 3000}
#define CFG_LOW_GRAMS          200     // sotto questa soglia i grammi diventano rossi
#define CFG_ARCHIVE_MAX        40      // bobine massime in archivio
#define CFG_AMS_NAME           "AMS Lite"   // nome mostrato in cima alla schermata AMS
// Versione del firmware: per pubblicarne una nuova vedi LEGGIMI, "Pubblicare un aggiornamento"
#define FW_VERSION             "1.2.0"
#define CFG_OTA_REPO           "menorc94/iris-firmware"   // repository GitHub delle release

// --- Schermo
#define CFG_DEFAULT_BRIGHTNESS 255     // 0..255 (255 = 100%)

// --- Sensore AHT20 + BMP280 (I2C)
// Cavo a 12 fili della scheda, contando dal grigio (vedi LEGGIMI): SDA = GPIO15 (6, marrone),
// SCL = GPIO16 (5, arancione), 3V3 = 7 rosso, GND = 8 nero. Verificato: AHT20 su 0x38, BMP280 su 0x77.
#define CFG_SENSOR_SDA         15
#define CFG_SENSOR_SCL         16
#define CFG_SENSOR_TEMP_OFFSET 0.0f    // correzione in °C (es. -1.5 se legge alto)

// --- Bambu Lab
// Il firmware legge soltanto. Se metti 1, alla connessione chiede alla
// stampante di inviare lo stato completo ("pushall"): non cambia nulla sulla
// stampante, ma tecnicamente è un messaggio inviato. Con 0 non invia mai
// nulla e aspetta che sia la stampante a mandare gli aggiornamenti.
#define CFG_BAMBU_PUSHALL      0
