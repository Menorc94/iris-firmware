// =====================================================================
//  Iris - contafilamento per Bambu Lab A1
//  Waveshare ESP32-S3-Touch-LCD-1.28 (GC9A01 240x240 + touch CST816)
//
//  - Stato stampante in sola lettura via MQTT cloud Bambu (niente modalità LAN)
//  - Conteggio grammi per bobina (esterna o slot AMS) + archivio bobine
//  - Configurazione dal telefono tramite hotspot "Contafilamento"
//
//  Core 1: interfaccia LVGL (loop)   Core 0: rete (net.cpp)
// =====================================================================
#include <sys/time.h>
#include <time.h>
#include "archive.h"
#include "config.h"
#include "display.h"
#include "model.h"
#include "net.h"
#include "ota.h"
#include "safety.h"
#include "sensor.h"
#include "settings.h"
#include "i18n.h"
#include "ui.h"
#include "widget.h"

// Finché NTP non risponde, parte dall'ora di compilazione
static void set_time_from_build() {
  static const char *m = "JanFebMarAprMayJunJulAugSepOctNovDec";
  char mon[4];
  struct tm t = {};
  sscanf(__DATE__, "%3s %d %d", mon, &t.tm_mday, &t.tm_year);
  sscanf(__TIME__, "%d:%d:%d", &t.tm_hour, &t.tm_min, &t.tm_sec);
  t.tm_mon = (strstr(m, mon) - m) / 3;
  t.tm_year -= 1900;
  t.tm_isdst = -1;
  struct timeval tv = {mktime(&t), 0};
  settimeofday(&tv, nullptr);
}

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.printf("\n[boot] Iris - PSRAM %u KB, heap %u KB\n", ESP.getPsramSize() / 1024,
                ESP.getFreeHeap() / 1024);

  setenv("TZ", CFG_TIMEZONE, 1);
  tzset();
  set_time_from_build();

  safety_boot();      // 3 avvii di fila non riusciti -> configurazione cancellata
  settings_load();    // configurazione rovinata o incompleta -> configurazione dal telefono
  i18n_init();        // lingua salvata (italiano se non ancora scelta)
  model_init();
  archive_init();

  display_init(settings().brightness);
  safety_emergency_check();   // dito sullo schermo 5 s all'accensione -> ripristino
  ui_init(!settings_has_wifi());   // primo avvio (o dopo un reset): animazione di benvenuto
  sensor_init();
  net_start();
  widget_start();     // widget iPhone (ntfy.sh): non invia niente finché non si accende
  safety_start_watchdog();
}

void loop() {
  ui_loop();
  display_loop();
  ota_loop();
  safety_loop(ui_clock_visible());
}
