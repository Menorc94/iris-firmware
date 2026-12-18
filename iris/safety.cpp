#include "safety.h"
#include "display.h"
#include "settings.h"
#include "i18n.h"
#include <Preferences.h>
#include <esp_task_wdt.h>
#include <lvgl.h>
LV_FONT_DECLARE(font_b18);

#define MAX_FAILED_BOOTS   3
#define CLOCK_STABLE_MS    10000
#define WDT_TIMEOUT_MS     10000    // interfaccia ferma per 10 s -> riavvio
#define NET_STUCK_MS       180000  // task di rete fermo per 3 minuti -> riavvio
#define EMERGENCY_HOLD_MS  5000

static volatile uint32_t s_net_alive = 0;
static bool s_boot_ok = false;

static void set_fails(uint8_t n) {
  Preferences p;
  if (p.begin("boot", false)) {
    p.putUChar("fails", n);
    p.end();
  }
}

void safety_boot() {
  uint8_t fails = 0;
  Preferences p;
  if (p.begin("boot", true)) {
    fails = p.getUChar("fails", 0);
    p.end();
  }
  if (fails >= MAX_FAILED_BOOTS) {
    Serial.printf("[sicurezza] %u avvii di fila non riusciti: configurazione cancellata\n", fails);
    settings_reset();   // Wi-Fi, account, stampante; grammi e archivio restano
    fails = 0;
  }
  set_fails(fails + 1);   // azzerato quando l'orologio è stabile
  if (fails) Serial.printf("[sicurezza] avvio %u dopo un avvio non riuscito\n", fails + 1);
}

void safety_restart() {
  set_fails(0);
  delay(200);
  ESP.restart();
}

// Pausa che tiene viva l'interfaccia (e il watchdog, se attivo)
static void ui_wait(uint32_t ms) {
  uint32_t t0 = millis();
  while (millis() - t0 < ms) {
    lv_timer_handler();
    delay(10);
  }
}

void safety_emergency_check() {
  if (!display_touch_pressed()) return;
  lv_obj_t *scr = lv_screen_active();
  lv_obj_set_style_bg_color(scr, lv_color_hex(0x15171D), 0);
  lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
  lv_obj_t *l = lv_label_create(scr);
  lv_obj_set_style_text_color(l, lv_color_white(), 0);
  lv_obj_set_style_text_font(l, &font_b18, 0);
  lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_center(l);
  uint32_t t0 = millis();
  int last = -1;
  while (display_touch_pressed()) {
    uint32_t el = millis() - t0;
    if (el >= EMERGENCY_HOLD_MS) {
      lv_label_set_text(l, T(S_RESETTING));
      lv_obj_center(l);
      ui_wait(300);
      Serial.println("[sicurezza] ripristino di emergenza: configurazione cancellata");
      settings_reset();
      ui_wait(1200);
      safety_restart();   // riparte da zero con la configurazione dal telefono
    }
    int left = (EMERGENCY_HOLD_MS - el + 999) / 1000;
    if (left != last) {
      last = left;
      lv_label_set_text_fmt(l, T(S_HOLD_TO_RESET_FMT), left);
      lv_obj_center(l);
    }
    ui_wait(50);
  }
  lv_obj_delete(l);   // dito tolto prima: avvio normale
}

void safety_start_watchdog() {
  esp_task_wdt_config_t cfg = {WDT_TIMEOUT_MS, 1 << 0, true};   // idle del core 0 + panic
  esp_task_wdt_reconfigure(&cfg);
  enableLoopWDT();   // il loop() dell'interfaccia deve girare: se si pianta, riavvio
  s_net_alive = millis();
  Serial.println("[sicurezza] watchdog attivo");
}

void safety_net_alive() { s_net_alive = millis(); }

void safety_loop(bool on_clock) {
  // Avvio riuscito = l'orologio è comparso (niente sopra) e poi per 10 s nessun blocco.
  // Dopo che è comparso si può anche cambiare schermata.
  static uint32_t clock_since = 0;
  uint32_t now = millis();
  if (!s_boot_ok) {
    if (!clock_since) {
      if (on_clock) clock_since = now ? now : 1;
    } else if (now - clock_since >= CLOCK_STABLE_MS) {
      s_boot_ok = true;
      set_fails(0);
      Serial.println("[sicurezza] avvio riuscito");
    }
  }
  // Con il segno: l'altro core può aggiornare s_net_alive DOPO la lettura di "now", e senza segno la
  // differenza diventava enorme (riavvii a caso, di solito proprio all'"avvio riuscito")
  if (s_net_alive && (int32_t)(now - s_net_alive) > (int32_t)NET_STUCK_MS) {
    Serial.println("[sicurezza] il task di rete non risponde da 3 minuti: riavvio");
    delay(200);
    ESP.restart();   // conta come avvio non riuscito
  }
}
