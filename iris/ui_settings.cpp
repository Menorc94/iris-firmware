// Schermata 6: IMPOSTAZIONI (anteprima iris_8_impostazioni)
// Griglia 2x2 (Wi-Fi, Stampante, Sensore, Luce) con pallino di stato, Aggiorna e Info.
// "Configura dal telefono" è nel dettaglio del Wi-Fi.
#include "ui_internal.h"
#include "display.h"
#include "net.h"
#include "ota.h"
#include "settings.h"

enum { T_WIFI, T_PRINTER, T_SENSOR, T_LIGHT };
static lv_obj_t *s_dot[4], *s_light_lbl, *s_info;
static Model s_m;   // ultima copia, per i dettagli al tocco

// ------------------------------------------------------------------ dettagli
static void tile_cb(lv_event_t *e);

static lv_obj_t *tile(lv_obj_t *parent, int idx, int x, int y, UiIcon icon, int iw, int ih, lv_color_t ic,
                      const char *label) {
  lv_obj_t *t = ui_box(parent, 74, 58, COL_CARD, LV_OPA_COVER, 12);
  lv_obj_set_pos(t, x, y);
  lv_obj_add_flag(t, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_bg_color(t, COL_LINE, LV_STATE_PRESSED);
  lv_obj_add_event_cb(t, tile_cb, LV_EVENT_CLICKED, (void *)(intptr_t)idx);
  lv_obj_t *i = ui_icon(t, icon, ic, iw, ih);
  lv_obj_align(i, LV_ALIGN_TOP_MID, 0, 31 - ih);   // icone appoggiate alla stessa riga
  lv_obj_t *l = ui_label(t, &font_r14, lv_color_hex(0xDCDDE0), label);
  lv_obj_set_width(l, 72);   // una sola riga: se non ci sta, scorre
  lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_SCROLL_CIRCULAR);
  lv_obj_align(l, LV_ALIGN_BOTTOM_MID, 0, -4);
  if (idx != T_LIGHT) {
    s_dot[idx] = ui_dot(t, 8, COL_RED);
    lv_obj_align(s_dot[idx], LV_ALIGN_TOP_RIGHT, -7, 7);
  }
  return l;
}

// ------------------------------------------------------------------ luminosità
static lv_obj_t *s_bright = nullptr, *s_bright_pct;

static void bright_cb(lv_event_t *e) {
  lv_obj_t *sl = (lv_obj_t *)lv_event_get_target(e);
  int v = lv_slider_get_value(sl);
  display_set_brightness(v);
  lv_label_set_text_fmt(s_bright_pct, "%d%%", (v * 100 + 127) / 255);
  lv_label_set_text_fmt(s_light_lbl, "Luce %d%%", (v * 100 + 127) / 255);
}

static void bright_close_cb(lv_event_t *) {
  settings_save_brightness(display_get_brightness());
  lv_obj_delete_async(s_bright);
  s_bright = nullptr;
}

static void open_brightness() {
  if (s_bright || dlg_open()) return;
  s_bright = lv_obj_create(lv_layer_top());
  lv_obj_remove_style_all(s_bright);
  lv_obj_set_size(s_bright, 240, 240);
  lv_obj_set_style_bg_color(s_bright, COL_BG, 0);
  lv_obj_set_style_bg_opa(s_bright, LV_OPA_COVER, 0);
  lv_obj_add_flag(s_bright, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(s_bright, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *sun = ui_icon(s_bright, ICON_SUN, COL_ORANGE, 34, 34);
  lv_obj_align(sun, LV_ALIGN_TOP_MID, 0, 40);
  lv_obj_t *t = ui_label(s_bright, &font_b18, COL_TEXT, "Luminosità");
  lv_obj_align(t, LV_ALIGN_TOP_MID, 0, 80);
  s_bright_pct = ui_label(s_bright, &font_n32, COL_TEXT, "");
  lv_obj_align(s_bright_pct, LV_ALIGN_TOP_MID, 0, 104);

  lv_obj_t *sl = lv_slider_create(s_bright);
  lv_obj_set_size(sl, 160, 10);
  lv_obj_align(sl, LV_ALIGN_TOP_MID, 0, 160);
  lv_slider_set_range(sl, 13, 255);   // minimo 5%: lo schermo non si spegne mai del tutto
  lv_slider_set_value(sl, display_get_brightness(), LV_ANIM_OFF);
  lv_obj_set_style_bg_color(sl, COL_TRACK, LV_PART_MAIN);
  lv_obj_set_style_bg_opa(sl, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_bg_color(sl, COL_ORANGE, LV_PART_INDICATOR);
  lv_obj_set_style_bg_color(sl, COL_TEXT, LV_PART_KNOB);
  lv_obj_set_style_pad_all(sl, 6, LV_PART_KNOB);
  lv_obj_set_ext_click_area(sl, 14);
  lv_obj_add_event_cb(sl, bright_cb, LV_EVENT_VALUE_CHANGED, nullptr);
  lv_obj_send_event(sl, LV_EVENT_VALUE_CHANGED, nullptr);

  lv_obj_t *ok = ui_button(s_bright, "OK", COL_GREEN, 80, 29);
  lv_obj_align(ok, LV_ALIGN_TOP_MID, 0, 197);
  lv_obj_add_event_cb(ok, bright_close_cb, LV_EVENT_CLICKED, nullptr);
}

// Configura = riapre l'hotspot per la configurazione dal telefono
static void wifi_cb(int r, void *) {
  if (r == 1) net_request_portal(true);
}

static void tile_cb(lv_event_t *e) {
  int idx = (int)(intptr_t)lv_event_get_user_data(e);
  char txt[128];
  switch (idx) {
    case T_WIFI:
      if (s_m.ip[0]) snprintf(txt, sizeof(txt), "%s\nCollegato · %s", s_m.wifi_ssid, s_m.ip);
      else if (s_m.wifi_ssid[0]) snprintf(txt, sizeof(txt), "%s\nNon collegato", s_m.wifi_ssid);
      else snprintf(txt, sizeof(txt), "Da configurare dal telefono");
      dlg_confirm("Wi-Fi", txt, "Configura", "OK", wifi_cb, nullptr);
      break;
    case T_PRINTER:
      snprintf(txt, sizeof(txt), "%s\n%s", s_m.printer_name[0] ? s_m.printer_name : "Nessuna stampante",
               s_m.net_msg[0] ? s_m.net_msg : "--");
      dlg_confirm("Stampante", txt, "OK", nullptr, nullptr, nullptr);
      break;
    case T_SENSOR:
      if (s_m.sensor_ok) {
        char t[12] = "--", h[12] = "--", p[16] = "";
        if (!isnan(s_m.temp)) snprintf(t, sizeof(t), "%.1f °C", s_m.temp);
        if (!isnan(s_m.hum)) snprintf(h, sizeof(h), "%.0f%%", s_m.hum);
        if (!isnan(s_m.pressure)) snprintf(p, sizeof(p), "\n%.0f hPa", s_m.pressure);
        for (char *c = t; *c; c++) if (*c == '.') *c = ',';
        snprintf(txt, sizeof(txt), "Collegato\n%s · %s%s", t, h, p);
      } else {
        snprintf(txt, sizeof(txt), "Non collegato\n(AHT20+BMP280 su SDA %d, SCL %d)", CFG_SENSOR_SDA, CFG_SENSOR_SCL);
      }
      dlg_confirm("Sensore", txt, "OK", nullptr, nullptr, nullptr);
      break;
    case T_LIGHT: open_brightness(); break;
  }
}

// ------------------------------------------------------------------ Aggiorna (OTA da GitHub)
// Finestra sopra a tutto: messaggio, barra con percentuale. Si chiude da sola dopo 3 s se non
// c'è niente da fare o se l'aggiornamento non riesce; il firmware attuale resta com'è.
static lv_obj_t *s_ota = nullptr, *s_ota_msg, *s_ota_bar, *s_ota_pct;
static lv_timer_t *s_ota_timer = nullptr;
static uint32_t s_ota_close_at = 0;

static void ota_close() {
  if (s_ota_timer) lv_timer_delete(s_ota_timer);
  s_ota_timer = nullptr;
  if (s_ota) lv_obj_delete(s_ota);
  s_ota = nullptr;
}

static void ota_tick(lv_timer_t *) {
  OtaStatus st = ota_status();
  bool bar = false;
  switch (st.phase) {
    case OTA_CHECKING: lv_label_set_text(s_ota_msg, "Controllo aggiornamenti…"); break;
    case OTA_LATEST: lv_label_set_text(s_ota_msg, "Ultima versione già installata"); break;
    case OTA_DOWNLOADING:
      lv_label_set_text_fmt(s_ota_msg, "Aggiornamento alla versione %s…", st.version);
      lv_bar_set_value(s_ota_bar, st.percent, LV_ANIM_OFF);
      lv_label_set_text_fmt(s_ota_pct, "%d%%", st.percent);
      bar = true;
      break;
    case OTA_DONE:
      lv_label_set_text(s_ota_msg, "Fatto, riavvio…");
      lv_bar_set_value(s_ota_bar, 100, LV_ANIM_OFF);
      lv_label_set_text(s_ota_pct, "100%");
      bar = true;
      break;
    case OTA_FAILED: lv_label_set_text(s_ota_msg, "Aggiornamento non riuscito"); break;
    default: break;
  }
  if (bar) {
    lv_obj_remove_flag(s_ota_bar, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(s_ota_pct, LV_OBJ_FLAG_HIDDEN);
  }
  if (st.phase == OTA_LATEST || st.phase == OTA_FAILED) {
    if (!s_ota_close_at) s_ota_close_at = millis() + 3000;
    else if ((int32_t)(millis() - s_ota_close_at) >= 0) ota_close();
  }
}

static void update_cb(lv_event_t *) {
  if (s_ota || dlg_open()) return;
  s_ota = lv_obj_create(lv_layer_top());
  lv_obj_remove_style_all(s_ota);
  lv_obj_set_size(s_ota, 240, 240);
  lv_obj_set_style_bg_color(s_ota, COL_BG, 0);
  lv_obj_set_style_bg_opa(s_ota, LV_OPA_COVER, 0);
  lv_obj_add_flag(s_ota, LV_OBJ_FLAG_CLICKABLE);   // blocca i tocchi sotto
  lv_obj_remove_flag(s_ota, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *t = ui_label(s_ota, &font_b18, COL_TEXT, "Aggiorna");
  lv_obj_align(t, LV_ALIGN_TOP_MID, 0, 52);
  lv_obj_t *v = ui_label(s_ota, &font_r14, COL_DIM, "installata v" FW_VERSION);
  lv_obj_align(v, LV_ALIGN_TOP_MID, 0, 78);

  s_ota_msg = ui_label(s_ota, &font_b15, COL_TEXT, "");
  lv_obj_set_width(s_ota_msg, 190);
  lv_obj_set_style_text_align(s_ota_msg, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(s_ota_msg, LV_LABEL_LONG_MODE_WRAP);
  lv_obj_align(s_ota_msg, LV_ALIGN_TOP_MID, 0, 108);

  s_ota_bar = lv_bar_create(s_ota);
  lv_obj_set_size(s_ota_bar, 160, 10);
  lv_obj_align(s_ota_bar, LV_ALIGN_TOP_MID, 0, 160);
  lv_bar_set_range(s_ota_bar, 0, 100);
  lv_obj_set_style_bg_color(s_ota_bar, COL_TRACK, LV_PART_MAIN);
  lv_obj_set_style_bg_opa(s_ota_bar, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_bg_color(s_ota_bar, COL_CYAN, LV_PART_INDICATOR);
  lv_obj_set_style_bg_opa(s_ota_bar, LV_OPA_COVER, LV_PART_INDICATOR);
  lv_obj_add_flag(s_ota_bar, LV_OBJ_FLAG_HIDDEN);
  s_ota_pct = ui_label(s_ota, &font_b15, COL_CYAN, "0%");
  lv_obj_align(s_ota_pct, LV_ALIGN_TOP_MID, 0, 176);
  lv_obj_add_flag(s_ota_pct, LV_OBJ_FLAG_HIDDEN);

  s_ota_close_at = 0;
  ota_start();
  ota_tick(nullptr);
  s_ota_timer = lv_timer_create(ota_tick, 200, nullptr);
}

// ------------------------------------------------------------------ Info e ripristino di fabbrica
// Pagina Info: versione, iris.local, rete Wi-Fi, IP. In fondo "Ripristino di fabbrica", piccolo
// e rosso: va tenuto premuto 3 s (l'anello si riempie), poi chiede conferma; senza tocchi per
// 10 s la conferma si annulla da sola.
static lv_obj_t *s_info_pg = nullptr, *s_fr_ring = nullptr, *s_ask = nullptr, *s_ask_no = nullptr;
static lv_timer_t *s_fr_timer = nullptr, *s_ask_timer = nullptr;
static uint32_t s_fr_press = 0, s_ask_touch = 0;

static void info_close_cb(lv_event_t *) {
  if (s_fr_timer) lv_timer_delete(s_fr_timer);
  s_fr_timer = nullptr;
  lv_obj_delete_async(s_info_pg);
  s_info_pg = nullptr;
}

static lv_obj_t *page(lv_obj_t *parent) {
  lv_obj_t *p = lv_obj_create(parent);
  lv_obj_remove_style_all(p);
  lv_obj_set_size(p, 240, 240);
  lv_obj_set_style_bg_color(p, COL_BG, 0);
  lv_obj_set_style_bg_opa(p, LV_OPA_COVER, 0);
  lv_obj_add_flag(p, LV_OBJ_FLAG_CLICKABLE);   // blocca i tocchi sotto
  lv_obj_remove_flag(p, LV_OBJ_FLAG_SCROLLABLE);
  return p;
}

// --- conferma
static void ask_close() {
  if (s_ask_timer) lv_timer_delete(s_ask_timer);
  s_ask_timer = nullptr;
  if (s_ask) lv_obj_delete_async(s_ask);
  s_ask = nullptr;
}

static void ask_tick(lv_timer_t *) {
  int left = 10 - (int)((millis() - s_ask_touch) / 1000);
  if (left <= 0) {
    Serial.println("[ui] ripristino annullato (nessun tocco per 10 s)");
    ask_close();
    return;
  }
  lv_label_set_text_fmt(lv_obj_get_child(s_ask_no, 0), "No · %d", left);
}

static void ask_touch_cb(lv_event_t *) { s_ask_touch = millis(); }
static void ask_no_cb(lv_event_t *) { ask_close(); }
static void ask_yes_cb(lv_event_t *) {
  ask_close();
  Serial.println("[ui] ripristino di fabbrica");
  net_request_reset();
}

static void ask_show() {
  s_ask = page(lv_layer_top());
  lv_obj_add_event_cb(s_ask, ask_touch_cb, LV_EVENT_PRESSED, nullptr);
  lv_obj_t *t = ui_label(s_ask, &font_b18, COL_TEXT, "Vuoi davvero ripristinare Iris?");
  lv_obj_set_width(t, 170);
  lv_obj_set_style_text_align(t, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(t, LV_LABEL_LONG_MODE_WRAP);
  lv_obj_align(t, LV_ALIGN_TOP_MID, 0, 46);
  lv_obj_t *d = ui_label(s_ask, &font_r14, COL_DIM, "Si cancellano Wi-Fi, account e stampante. Grammi e archivio restano.");
  lv_obj_set_width(d, 184);
  lv_obj_set_style_text_align(d, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(d, LV_LABEL_LONG_MODE_WRAP);
  lv_obj_align(d, LV_ALIGN_TOP_MID, 0, 96);

  s_ask_no = ui_button(s_ask, "No · 10", COL_BUTTON, 110, 32);   // grande
  lv_obj_align(s_ask_no, LV_ALIGN_TOP_MID, 0, 152);
  lv_obj_add_event_cb(s_ask_no, ask_no_cb, LV_EVENT_CLICKED, nullptr);
  lv_obj_t *yes = ui_button_outline(s_ask, "Sì", COL_RED, COL_PINK, 52, 24);   // piccolo
  lv_obj_align(yes, LV_ALIGN_TOP_MID, 0, 192);
  lv_obj_add_event_cb(yes, ask_yes_cb, LV_EVENT_CLICKED, nullptr);
  for (lv_obj_t *b : {s_ask_no, yes}) lv_obj_add_event_cb(b, ask_touch_cb, LV_EVENT_PRESSED, nullptr);

  s_ask_touch = millis();
  s_ask_timer = lv_timer_create(ask_tick, 250, nullptr);
}

// --- tenere premuto 3 s
static void fr_tick(lv_timer_t *) {
  uint32_t el = millis() - s_fr_press;
  lv_arc_set_value(s_fr_ring, min<uint32_t>(el * 100 / 3000, 100));
  if (el >= 3000) {
    lv_timer_delete(s_fr_timer);
    s_fr_timer = nullptr;
    lv_arc_set_value(s_fr_ring, 0);
    lv_indev_wait_release(lv_indev_active());
    ask_show();
  }
}

static void fr_ev_cb(lv_event_t *e) {
  lv_event_code_t c = lv_event_get_code(e);
  if (c == LV_EVENT_PRESSED) {
    s_fr_press = millis();
    if (!s_fr_timer) s_fr_timer = lv_timer_create(fr_tick, 30, nullptr);
  } else if (c == LV_EVENT_RELEASED || c == LV_EVENT_PRESS_LOST) {
    if (s_fr_timer) lv_timer_delete(s_fr_timer);
    s_fr_timer = nullptr;
    lv_arc_set_value(s_fr_ring, 0);   // lasciato prima dei 3 s: non succede niente
  }
}

static lv_obj_t *info_row(lv_obj_t *p, int y, const char *key, const char *val) {
  lv_obj_t *l = ui_label(p, &font_r14, COL_TEXT, "");
  lv_label_set_text_fmt(l, "#8E9099 %s#  %s", key, val);
  lv_label_set_recolor(l, true);
  lv_obj_set_width(l, 180);
  lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_SCROLL_CIRCULAR);
  lv_obj_align(l, LV_ALIGN_TOP_MID, 0, y);
  return l;
}

static void info_cb(lv_event_t *) {
  if (s_info_pg || dlg_open()) return;
  s_info_pg = page(lv_layer_top());
  lv_obj_t *t = ui_label(s_info_pg, &font_b18, COL_TEXT, "Info");
  lv_obj_align(t, LV_ALIGN_TOP_MID, 0, 24);
  info_row(s_info_pg, 52, "Versione", "v" FW_VERSION);
  info_row(s_info_pg, 71, "Indirizzo", "iris.local");
  info_row(s_info_pg, 90, "Wi-Fi", s_m.wifi_ssid[0] ? s_m.wifi_ssid : "--");
  info_row(s_info_pg, 109, "IP", s_m.ip[0] ? s_m.ip : "non collegato");

  lv_obj_t *ok = ui_button(s_info_pg, "Chiudi", COL_GREEN, 84, 28);
  lv_obj_align(ok, LV_ALIGN_TOP_MID, 0, 134);
  lv_obj_add_event_cb(ok, info_close_cb, LV_EVENT_CLICKED, nullptr);

  // "Ripristino di fabbrica": anello + scritta, tutto da tenere premuto
  lv_obj_t *fr = ui_box(s_info_pg, 168, 46, COL_BG, LV_OPA_TRANSP);
  lv_obj_align(fr, LV_ALIGN_TOP_MID, 0, 166);
  lv_obj_add_flag(fr, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_ext_click_area(fr, 4);
  lv_obj_add_event_cb(fr, fr_ev_cb, LV_EVENT_ALL, nullptr);
  s_fr_ring = lv_arc_create(fr);
  lv_obj_set_size(s_fr_ring, 20, 20);
  lv_obj_align(s_fr_ring, LV_ALIGN_TOP_MID, 0, 0);
  lv_arc_set_rotation(s_fr_ring, 270);
  lv_arc_set_bg_angles(s_fr_ring, 0, 360);
  lv_arc_set_range(s_fr_ring, 0, 100);
  lv_arc_set_value(s_fr_ring, 0);
  lv_obj_remove_style(s_fr_ring, nullptr, LV_PART_KNOB);
  lv_obj_remove_flag(s_fr_ring, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_arc_width(s_fr_ring, 3, LV_PART_MAIN);
  lv_obj_set_style_arc_width(s_fr_ring, 3, LV_PART_INDICATOR);
  lv_obj_set_style_arc_color(s_fr_ring, COL_TRACK, LV_PART_MAIN);
  lv_obj_set_style_arc_color(s_fr_ring, COL_RED, LV_PART_INDICATOR);
  lv_obj_t *l = ui_label(fr, &font_r14, COL_RED, "Ripristino di fabbrica");
  lv_obj_align(l, LV_ALIGN_TOP_MID, 0, 24);
}
// Per le catture di prova (demo)
void ui_settings_show_info() { info_cb(nullptr); }
void ui_settings_show_ask() { ask_show(); }
void ui_settings_close_pages() {
  ask_close();
  if (s_info_pg) info_close_cb(nullptr);
}

void ui_settings_create(lv_obj_t *t) {
  lv_obj_t *title = ui_label(t, &font_b18, COL_TEXT, "Impostazioni");
  lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 21);

  tile(t, T_WIFI, 43, 44, ICON_WIFI, 26, 17, COL_TEXT, "Wi-Fi");
  tile(t, T_PRINTER, 123, 44, ICON_PRINTER, 22, 19, COL_TEXT, "Stampante");
  tile(t, T_SENSOR, 43, 106, ICON_THERMO, 9, 24, COL_TEXT, "Sensore");
  s_light_lbl = tile(t, T_LIGHT, 123, 106, ICON_SUN, 26, 26, COL_ORANGE, "Luce");

  s_info = ui_label(t, &font_r14, COL_DIM, "");
  lv_obj_set_width(s_info, 170);
  lv_obj_set_style_text_align(s_info, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(s_info, LV_LABEL_LONG_MODE_SCROLL_CIRCULAR);
  lv_obj_align(s_info, LV_ALIGN_TOP_MID, 0, 165);

  lv_obj_t *upd = ui_button(t, "Aggiorna", COL_BUTTON, 71, 26);
  lv_obj_set_pos(upd, 49, 184);
  lv_obj_add_event_cb(upd, update_cb, LV_EVENT_CLICKED, nullptr);

  lv_obj_t *inf = ui_button_outline(t, "Info", COL_LINE, COL_TEXT, 66, 26);
  lv_obj_set_pos(inf, 124, 184);
  lv_obj_add_event_cb(inf, info_cb, LV_EVENT_CLICKED, nullptr);

  lv_label_set_text_fmt(s_light_lbl, "Luce %d%%", (display_get_brightness() * 100 + 127) / 255);
}

void ui_settings_update(const Model &m) {
  s_m = m;
  lv_obj_set_style_bg_color(s_dot[T_WIFI], m.ip[0] ? COL_OK : COL_RED, 0);
  lv_obj_set_style_bg_color(s_dot[T_PRINTER], m.net == NET_ONLINE ? COL_OK : COL_RED, 0);
  lv_obj_set_style_bg_color(s_dot[T_SENSOR], m.sensor_ok ? COL_OK : COL_RED, 0);
  lv_label_set_text(s_info, "iris.local · v" FW_VERSION);
}
