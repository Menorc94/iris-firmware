// Strumenti di sviluppo via seriale (115200), non servono nell'uso normale:
//   demo clock|print|printw|end|spool|ams|archive|confirm|new|settings   -> schermata con dati di prova
//   demo off      -> torna ai dati veri
//   shot          -> cattura lo schermo (tools\screenshot.ps1 lo salva come PNG)
//   sim           -> stampa simulata sul modello vero (prova del ritorno all'orologio)
//   tile?         -> numero della schermata attiva (0 = orologio)
//   setg S G      -> imposta i grammi dello slot S (4 = esterna)
//   lang it|en    -> cambia lingua (come il pulsante Lingua; viene salvata)
//   demo lang     -> pagina di scelta della lingua
//   ota           -> controllo aggiornamenti (come il pulsante Aggiorna)
//   demo widget   -> pagina Widget iPhone (Info -> Widget)
#include "ui_internal.h"
#include "display.h"
#include "ota.h"
#include "archive.h"

static Model s_demo;
static bool s_active = false;
static uint32_t s_demo_rev = 0x80000000u;

bool ui_demo_active() { return s_active; }
const Model *ui_demo_model() { return &s_demo; }


static void set_slot(int i, const char *type, uint32_t rgb, float g, float init) {
  Slot &s = s_demo.slot[i];
  s.present = true;
  strlcpy(s.type, type, sizeof(s.type));
  s.color = rgb;
  s.known = true;
  s.grams = g;
  s.initial = init;
}

static void base() {
  s_demo = Model();
  s_demo.have_printer_data = true;
  s_demo.temp = 21.2f;
  s_demo.hum = 48;
  s_demo.net = NET_ONLINE;
  strlcpy(s_demo.ip, "192.168.1.4", sizeof(s_demo.ip));
  strlcpy(s_demo.wifi_ssid, "CasaWiFi", sizeof(s_demo.wifi_ssid));
  strlcpy(s_demo.printer_name, "A1", sizeof(s_demo.printer_name));
  strlcpy(s_demo.net_msg, T(S_CONNECTED), sizeof(s_demo.net_msg));
  set_slot(SLOT_EXT, "PLA", 0xE24B4A, 399, 1000);
}

static void print_demo(uint32_t rgb) {
  base();
  set_slot(SLOT_EXT, "PLA", rgb, 399, 1000);
  PrintInfo &p = s_demo.print;
  p.state = PS_RUNNING;
  strlcpy(p.file, "pallina_natale.3mf", sizeof(p.file));
  p.percent = 68;
  p.remaining_min = 42;
  p.layer = 112;
  p.total_layers = 165;
  p.nozzle = 220;
  p.bed = 65;
}

// "sim": stampa finta sul modello VERO (stessa strada dei messaggi MQTT): parte, dopo 4 s finisce,
// poi per 2 minuti arrivano aggiornamenti con lo stato "finito" come fa la stampante accesa.
// Alla fine i grammi delle bobine tornano com'erano: la prova non consuma filamento vero.
static lv_timer_t *s_sim = nullptr;
static int s_sim_t = 0;
static float s_sim_grams[SLOT_COUNT];
static LastPrint s_sim_last;

static void sim_set(PrintState st, int pct) {
  model_lock();
  Model &m = model();
  PrintState old = m.print.state;
  m.print.state = st;
  m.print.percent = pct;
  m.print.layer = 16 * pct / 100;
  m.print.total_layers = 16;
  if (old != st) model_print_state_changed(old, st);
  model_touch();
  model_unlock();
}

static void sim_cb(lv_timer_t *) {
  s_sim_t++;
  if (s_sim_t == 1) sim_set(PS_RUNNING, 50);
  else if (s_sim_t == 4) sim_set(PS_FINISH, 100);
  else if (s_sim_t > 4) sim_set(PS_FINISH, 100);   // stampante accesa, stato "finito"
  if (s_sim_t >= 125) {
    for (int i = 0; i < SLOT_COUNT; i++)
      if (model().slot[i].known) model_correct_grams(i, s_sim_grams[i]);
    model_set_last(s_sim_last);
    lv_timer_delete(s_sim);
    s_sim = nullptr;
    Serial.println("[demo] sim finita");
  }
}

static void command(const char *c) {
  if (!strcmp(c, "shot")) {
    display_screenshot();
    return;
  }
  if (!strcmp(c, "ota")) {   // come il pulsante Aggiorna, senza la finestra
    ota_start();
    return;
  }
  if (!strcmp(c, "tile?")) {
    Serial.printf("[demo] tile attiva %d\n", ui_active_tile());
    return;
  }
  if (!strcmp(c, "sim")) {
    s_active = false;
    s_sim_t = 0;
    if (!s_sim) {
      for (int i = 0; i < SLOT_COUNT; i++) s_sim_grams[i] = model().slot[i].grams;
      s_sim_last = model().last;
    }
    if (!s_sim) s_sim = lv_timer_create(sim_cb, 1000, nullptr);
    Serial.println("[demo] sim stampa: parte, finisce dopo 4 s");
    return;
  }
  int gs;
  float gg;
  if (sscanf(c, "setg %d %f", &gs, &gg) == 2 && gs >= 0 && gs < SLOT_COUNT) {   // setg <slot> <grammi>
    model_correct_grams(gs, gg);
    Serial.printf("[demo] slot %d = %.2f g\n", gs, gg);
    return;
  }
  Lang lg;
  if (!strncmp(c, "lang ", 5) && i18n_parse(c + 5, lg)) {
    i18n_change(lg);
    return;
  }
  if (strncmp(c, "demo ", 5)) return;
  const char *d = c + 5;
  dlg_dismiss();          // via la finestra o la fine stampa della demo precedente
  ui_settings_close_pages();
  ui_print_end_close();
  if (!strcmp(d, "off")) {
    s_active = false;
    ui_archive_update();
    Serial.println("[demo] spento");
    return;
  }
  s_active = true;
  base();
  int tile = 0;
  if (!strcmp(d, "print")) print_demo(0xE24B4A), tile = 1;
  else if (!strcmp(d, "printw")) print_demo(0xF2F2EE), tile = 1;
  else if (!strcmp(d, "end")) ui_print_end_show(true, 0xE24B4A, 1, 16);
  else if (!strcmp(d, "spool")) tile = 2;
  else if (!strcmp(d, "ams")) {
    s_demo.ams_present = true;
    s_demo.active_slot = 0;
    set_slot(0, "PLA", 0xE24B4A, 742, 1000);
    set_slot(1, "PETG-HF", 0xEEEEEE, 310, 1000);
    set_slot(2, "Silk", 0x3A8EE6, 890, 1000);
    set_slot(3, "PLA-CF", 0x8E8C80, 165, 1000);
    tile = 2;
  } else if (!strcmp(d, "archive")) {
    static const ArchEntry e[] = {{"PLA", 0x3A8EE6, 650, 1000}, {"PETG", 0xF2F2F2, 310, 1000}, {"PLA", 0xE24B4A, 399, 1000}};
    ui_archive_show(e, 3);
    tile = 3;
  } else if (!strcmp(d, "confirm")) {
    static char txt[40];
    snprintf(txt, sizeof(txt), "PLA %s · 399 g", color_name(0xE24B4A));
    dlg_spool_confirm(T(S_IS_THIS_Q), 0xE24B4A, txt, T(S_YES), T(S_NEW), nullptr, nullptr);
  }
  else if (!strcmp(d, "new")) dlg_grams(T(S_NEW_SPOOL_Q), 0xA4AAAC, "PETG", 1000, 1000, T(S_YES), nullptr, nullptr);
  else if (!strcmp(d, "list")) {
    static char n0[32], n1[32], n2[32];
    snprintf(n0, sizeof(n0), "PLA %s", color_name(0xE24B4A));
    snprintf(n1, sizeof(n1), "PLA %s", color_name(0xF55A74));
    snprintf(n2, sizeof(n2), "PETG-HF %s", color_name(0xFFFFFF));
    static const char *n[] = {n0, n1, n2}, *r[] = {"399 g", "650 g", "1,2 kg"};
    static const uint32_t col[] = {0xE24B4A, 0xF09595, 0xEEEEEE};
    dlg_list(T(S_WHICH_SPOOL_Q), n, r, col, 3, nullptr, nullptr);
  } else if (!strcmp(d, "info")) {
    tile = 4;
    ui_settings_show_info();
  } else if (!strcmp(d, "ask")) {
    tile = 4;
    ui_settings_show_ask();
  } else if (!strcmp(d, "widget")) {
    tile = 4;
    ui_settings_show_widget();
  } else if (!strcmp(d, "lang")) {
    tile = 4;
    ui_settings_show_lang();
  } else if (!strcmp(d, "settings")) tile = 4;
  s_demo.rev = ++s_demo_rev;
  ui_show_tile(tile);
  Serial.printf("[demo] %s\n", d);
}

void ui_demo_loop() {
  static char buf[40];
  static int n = 0;
  while (Serial.available()) {
    char ch = Serial.read();
    if (ch == '\r') continue;
    if (ch == '\n') {
      buf[n] = 0;
      n = 0;
      command(buf);
    } else if (n < (int)sizeof(buf) - 1) {
      buf[n++] = ch;
    }
  }
}
