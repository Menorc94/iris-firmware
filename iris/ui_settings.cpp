// Schermata 6: IMPOSTAZIONI (anteprima iris_8_impostazioni)
// Griglia 2x2 (Wi-Fi, Stampante, Sensore, Luce) con pallino di stato, Aggiorna e Info.
// "Configura dal telefono" è nel dettaglio del Wi-Fi.
#include "ui_internal.h"
#include "display.h"
#include "net.h"
#include "ota.h"
#include "settings.h"
#include "widget.h"
#include <time.h>

enum { T_WIFI, T_PRINTER, T_SENSOR, T_LIGHT };
static lv_obj_t *s_dot[4], *s_light_lbl;
static Model s_m;   // ultima copia, per i dettagli al tocco

// ------------------------------------------------------------------ dettagli
static void tile_cb(lv_event_t *e);
static void lang_close();

static lv_obj_t *tile(lv_obj_t *parent, int idx, int x, int y, UiIcon icon, int iw, int ih, lv_color_t ic,
                      const char *label) {
  lv_obj_t *t = ui_box(parent, 74, 52, COL_CARD, LV_OPA_COVER, 12);   // 52: sotto c'è posto per "Lingua"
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
  lv_label_set_text_fmt(s_light_lbl, T(S_LIGHT_FMT), (v * 100 + 127) / 255);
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
  lv_obj_t *t = ui_label(s_bright, &font_b18, COL_TEXT, T(S_BRIGHTNESS));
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

  lv_obj_t *ok = ui_button(s_bright, T(S_OK), COL_GREEN, 80, 29);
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
      if (s_m.ip[0]) snprintf(txt, sizeof(txt), T(S_WIFI_ON_FMT), s_m.wifi_ssid, s_m.ip);
      else if (s_m.wifi_ssid[0]) snprintf(txt, sizeof(txt), T(S_WIFI_OFF_FMT), s_m.wifi_ssid);
      else strlcpy(txt, T(S_SETUP_FROM_PHONE), sizeof(txt));
      dlg_confirm(T(S_WIFI), txt, T(S_CONFIGURE), T(S_OK), wifi_cb, nullptr);
      break;
    case T_PRINTER:
      snprintf(txt, sizeof(txt), "%s\n%s", s_m.printer_name[0] ? s_m.printer_name : T(S_NO_PRINTER),
               s_m.net_msg[0] ? s_m.net_msg : "--");
      dlg_confirm(T(S_PRINTER), txt, T(S_OK), nullptr, nullptr, nullptr);
      break;
    case T_SENSOR:
      if (s_m.sensor_ok) {
        char t[12] = "--", h[12] = "--", p[16] = "";
        if (!isnan(s_m.temp)) snprintf(t, sizeof(t), "%.1f °C", s_m.temp);
        if (!isnan(s_m.hum)) snprintf(h, sizeof(h), "%.0f%%", s_m.hum);
        if (!isnan(s_m.pressure)) snprintf(p, sizeof(p), "\n%.0f hPa", s_m.pressure);
        for (char *c = t; *c; c++) if (*c == '.') *c = ',';
        snprintf(txt, sizeof(txt), T(S_SENSOR_ON_FMT), t, h, p);
      } else {
        snprintf(txt, sizeof(txt), T(S_SENSOR_OFF_FMT), CFG_SENSOR_SDA, CFG_SENSOR_SCL);
      }
      dlg_confirm(T(S_SENSOR), txt, T(S_OK), nullptr, nullptr, nullptr);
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
    case OTA_CHECKING: lv_label_set_text(s_ota_msg, T(S_OTA_CHECKING)); break;
    case OTA_LATEST: lv_label_set_text(s_ota_msg, T(S_OTA_LATEST)); break;
    case OTA_DOWNLOADING:
      lv_label_set_text_fmt(s_ota_msg, T(S_OTA_DOWNLOADING_FMT), st.version);
      lv_bar_set_value(s_ota_bar, st.percent, LV_ANIM_OFF);
      lv_label_set_text_fmt(s_ota_pct, "%d%%", st.percent);
      bar = true;
      break;
    case OTA_DONE:
      lv_label_set_text(s_ota_msg, T(S_OTA_DONE));
      lv_bar_set_value(s_ota_bar, 100, LV_ANIM_OFF);
      lv_label_set_text(s_ota_pct, "100%");
      bar = true;
      break;
    case OTA_FAILED: lv_label_set_text(s_ota_msg, T(S_OTA_FAILED)); break;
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

  lv_obj_t *t = ui_label(s_ota, &font_b18, COL_TEXT, T(S_UPDATE));
  lv_obj_align(t, LV_ALIGN_TOP_MID, 0, 52);
  lv_obj_t *v = ui_label(s_ota, &font_r14, COL_DIM, "");
  lv_label_set_text_fmt(v, T(S_INSTALLED_FMT), FW_VERSION);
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
  lv_label_set_text_fmt(lv_obj_get_child(s_ask_no, 0), T(S_NO_FMT), left);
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
  lv_obj_t *t = ui_label(s_ask, &font_b18, COL_TEXT, T(S_RESET_Q));
  lv_obj_set_width(t, 170);
  lv_obj_set_style_text_align(t, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(t, LV_LABEL_LONG_MODE_WRAP);
  lv_obj_align(t, LV_ALIGN_TOP_MID, 0, 46);
  lv_obj_t *d = ui_label(s_ask, &font_r14, COL_DIM, T(S_RESET_TXT));
  lv_obj_set_width(d, 184);
  lv_obj_set_style_text_align(d, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(d, LV_LABEL_LONG_MODE_WRAP);
  lv_obj_align(d, LV_ALIGN_TOP_MID, 0, 96);

  s_ask_no = ui_button(s_ask, "", COL_BUTTON, 110, 32);   // grande
  lv_label_set_text_fmt(lv_obj_get_child(s_ask_no, 0), T(S_NO_FMT), 10);
  lv_obj_align(s_ask_no, LV_ALIGN_TOP_MID, 0, 152);
  lv_obj_add_event_cb(s_ask_no, ask_no_cb, LV_EVENT_CLICKED, nullptr);
  lv_obj_t *yes = ui_button_outline(s_ask, T(S_YES), COL_RED, COL_PINK, 52, 24);   // piccolo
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

// ------------------------------------------------------------------ Widget iPhone (ntfy.sh)
// Pagina aperta toccando la riga "Widget" in Info: interruttore acceso/spento (spento di
// default) con l'esito dell'ultimo invio, canale su due righe e QR con solo il nome del canale.
static lv_obj_t *s_wg_pg = nullptr, *s_wg_sw, *s_wg_state;
static lv_timer_t *s_wg_timer = nullptr;

static void widget_close() {
  if (s_wg_timer) lv_timer_delete(s_wg_timer);
  s_wg_timer = nullptr;
  if (s_wg_pg) lv_obj_delete_async(s_wg_pg);
  s_wg_pg = nullptr;
}
static void widget_close_cb(lv_event_t *) { widget_close(); }

static void widget_tick(lv_timer_t *) {
  WidgetStatus st = widget_status();
  if (st.enabled != lv_obj_has_state(s_wg_sw, LV_STATE_CHECKED)) {   // cambiato da iris.local
    if (st.enabled) lv_obj_add_state(s_wg_sw, LV_STATE_CHECKED);
    else lv_obj_remove_state(s_wg_sw, LV_STATE_CHECKED);
  }
  bool failed = st.enabled && st.last_code && st.last_code != 200;
  lv_obj_set_style_text_color(s_wg_state, !st.enabled ? COL_DIM : failed ? COL_RED : COL_OK, 0);
  if (!st.enabled) {
    lv_label_set_text(s_wg_state, T(S_WIDGET_OFF));
  } else if (failed) {
    lv_label_set_text(s_wg_state, T(S_WIDGET_FAILED));
  } else if (st.last_ok) {
    time_t t = st.last_ok;
    struct tm tm;
    localtime_r(&t, &tm);
    char hm[8];
    strftime(hm, sizeof(hm), "%H:%M", &tm);
    lv_label_set_text_fmt(s_wg_state, T(S_WIDGET_SENT_FMT), hm);
  } else {
    lv_label_set_text(s_wg_state, T(S_WIDGET_ON));
  }
}

static void widget_sw_cb(lv_event_t *e) {
  lv_obj_t *sw = (lv_obj_t *)lv_event_get_target(e);
  widget_set_enabled(lv_obj_has_state(sw, LV_STATE_CHECKED));
  widget_tick(nullptr);
}

static void widget_page_cb(lv_event_t *) {
  if (s_wg_pg) return;
  s_wg_pg = page(lv_layer_top());
  lv_obj_t *t = ui_label(s_wg_pg, &font_b15, COL_TEXT, T(S_WIDGET));
  lv_obj_align(t, LV_ALIGN_TOP_MID, 0, 20);

  // Interruttore + "Spento" / "Acceso" / "Inviato 19:30", centrati insieme
  lv_obj_t *row = lv_obj_create(s_wg_pg);
  lv_obj_remove_style_all(row);
  lv_obj_set_size(row, LV_SIZE_CONTENT, 24);
  lv_obj_align(row, LV_ALIGN_TOP_MID, 0, 40);
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(row, 8, 0);
  lv_obj_remove_flag(row, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_flag(row, LV_OBJ_FLAG_OVERFLOW_VISIBLE);   // area di tocco più grande dell'interruttore
  s_wg_sw = lv_switch_create(row);
  lv_obj_set_size(s_wg_sw, 42, 22);
  lv_obj_set_style_bg_color(s_wg_sw, COL_TRACK, LV_PART_MAIN);
  lv_obj_set_style_bg_opa(s_wg_sw, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_bg_color(s_wg_sw, COL_GREEN, LV_PART_INDICATOR | LV_STATE_CHECKED);
  lv_obj_set_style_bg_opa(s_wg_sw, LV_OPA_COVER, LV_PART_INDICATOR | LV_STATE_CHECKED);
  lv_obj_set_style_bg_color(s_wg_sw, COL_TEXT, LV_PART_KNOB);
  lv_obj_set_style_bg_opa(s_wg_sw, LV_OPA_COVER, LV_PART_KNOB);
  lv_obj_set_ext_click_area(s_wg_sw, 12);
  if (settings().widget) lv_obj_add_state(s_wg_sw, LV_STATE_CHECKED);
  lv_obj_add_event_cb(s_wg_sw, widget_sw_cb, LV_EVENT_VALUE_CHANGED, nullptr);
  s_wg_state = ui_label(row, &font_r14, COL_DIM, "");

  // "iris-" + 20 caratteri: su due righe (13 + 12) per leggerlo bene
  const String &ch = settings().ntfy_topic;
  String two = ch.length() > 13 ? ch.substring(0, 13) + "\n" + ch.substring(13) : ch;
  lv_obj_t *c = ui_label(s_wg_pg, &font_r14, COL_CYAN, two.c_str());
  lv_obj_set_style_text_align(c, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_align(c, LV_ALIGN_TOP_MID, 0, 65);

  // QR con SOLO il nome del canale, da copiare col telefono. 25 caratteri = 25x25 quadratini:
  // 75 px fanno 3 px esatti l'uno, come i QR della configurazione. Bordo bianco per la lettura.
  lv_obj_t *box = ui_box(s_wg_pg, 89, 89, lv_color_white(), LV_OPA_COVER);
  lv_obj_align(box, LV_ALIGN_TOP_MID, 0, 101);
  lv_obj_set_style_radius(box, 4, 0);
  lv_obj_t *qr = lv_qrcode_create(box);
  lv_qrcode_set_size(qr, 75);
  lv_qrcode_set_dark_color(qr, lv_color_black());
  lv_qrcode_set_light_color(qr, lv_color_white());
  lv_obj_center(qr);
  lv_qrcode_update(qr, ch.c_str(), ch.length());

  lv_obj_t *ok = ui_button(s_wg_pg, T(S_CLOSE), COL_GREEN, 84, 26);
  lv_obj_align(ok, LV_ALIGN_TOP_MID, 0, 194);
  lv_obj_add_event_cb(ok, widget_close_cb, LV_EVENT_CLICKED, nullptr);

  widget_tick(nullptr);
  s_wg_timer = lv_timer_create(widget_tick, 1000, nullptr);
}

static void info_cb(lv_event_t *) {
  if (s_info_pg || dlg_open()) return;
  s_info_pg = page(lv_layer_top());
  lv_obj_t *t = ui_label(s_info_pg, &font_b18, COL_TEXT, T(S_INFO));
  lv_obj_align(t, LV_ALIGN_TOP_MID, 0, 20);
  info_row(s_info_pg, 46, T(S_VERSION), "v" FW_VERSION);
  info_row(s_info_pg, 63, T(S_ADDRESS), "iris.local");
  info_row(s_info_pg, 80, T(S_WIFI), s_m.wifi_ssid[0] ? s_m.wifi_ssid : "--");
  info_row(s_info_pg, 97, T(S_IP), s_m.ip[0] ? s_m.ip : T(S_NOT_CONNECTED_LC));
  // Canale del widget iPhone (scorre se lungo); toccandolo si apre la pagina con l'interruttore
  lv_obj_t *wg = info_row(s_info_pg, 114, T(S_WIDGET_ROW), settings().ntfy_topic.c_str());
  lv_obj_add_flag(wg, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_ext_click_area(wg, 3);
  lv_obj_add_event_cb(wg, widget_page_cb, LV_EVENT_CLICKED, nullptr);

  lv_obj_t *ok = ui_button(s_info_pg, T(S_CLOSE), COL_GREEN, 84, 28);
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
  lv_obj_t *l = ui_label(fr, &font_r14, COL_RED, T(S_FACTORY_RESET));
  lv_obj_align(l, LV_ALIGN_TOP_MID, 0, 24);
}
// Per le catture di prova (demo)
void ui_settings_show_info() { info_cb(nullptr); }
void ui_settings_show_ask() { ask_show(); }
void ui_settings_show_widget() {
  info_cb(nullptr);
  widget_page_cb(nullptr);
}
void ui_settings_close_pages() {
  ask_close();
  widget_close();
  if (s_info_pg) info_close_cb(nullptr);
  if (s_bright) bright_close_cb(nullptr);
  lang_close();
}

// ------------------------------------------------------------------ Lingua
// Pagina con i due pulsanti "Italiano" / "English" (quello attuale pieno, l'altro contornato).
// La scelta vale subito: le schermate si ridisegnano senza riavvio (EV_LANG_CHANGED).
static lv_obj_t *s_lang_pg = nullptr;

static void lang_close() {
  if (s_lang_pg) lv_obj_delete_async(s_lang_pg);
  s_lang_pg = nullptr;
}

static void lang_pick_cb(lv_event_t *e) {
  Lang l = (Lang)(intptr_t)lv_event_get_user_data(e);
  lang_close();
  i18n_change(l);   // se è già quella scelta non succede niente
}

static void lang_close_cb(lv_event_t *) { lang_close(); }

static void lang_cb(lv_event_t *) {
  if (s_lang_pg || dlg_open()) return;
  s_lang_pg = page(lv_layer_top());
  // Titolo in tutte e due le lingue: chi non capisce quella attuale trova lo stesso la sua
  lv_obj_t *t = ui_label(s_lang_pg, &font_b18, COL_TEXT, T(S_LANG_TITLE));
  lv_obj_align(t, LV_ALIGN_TOP_MID, 0, 40);
  const Lang langs[] = {LANG_IT, LANG_EN};
  const int names[] = {S_LANG_NAME_IT, S_LANG_NAME_EN};
  for (int i = 0; i < 2; i++) {
    bool cur = i18n_lang() == langs[i];
    lv_obj_t *b = cur ? ui_button(s_lang_pg, T(names[i]), COL_GREEN, 150, 34)
                      : ui_button_outline(s_lang_pg, T(names[i]), COL_LINE, COL_TEXT, 150, 34);
    lv_obj_align(b, LV_ALIGN_TOP_MID, 0, 78 + i * 46);
    lv_obj_add_event_cb(b, lang_pick_cb, LV_EVENT_CLICKED, (void *)(intptr_t)langs[i]);
  }
  lv_obj_t *c = ui_button_outline(s_lang_pg, T(S_CANCEL), lv_color_hex(0x9A9CA3), lv_color_hex(0xE6E6E8), 92, 28);
  lv_obj_align(c, LV_ALIGN_TOP_MID, 0, 180);
  lv_obj_add_event_cb(c, lang_close_cb, LV_EVENT_CLICKED, nullptr);
}
void ui_settings_show_lang() { lang_cb(nullptr); }

void ui_settings_create(lv_obj_t *t) {
  lv_obj_t *title = ui_label(t, &font_b18, COL_TEXT, T(S_SETTINGS));
  lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 21);

  tile(t, T_WIFI, 43, 44, ICON_WIFI, 26, 17, COL_TEXT, T(S_WIFI));
  tile(t, T_PRINTER, 123, 44, ICON_PRINTER, 22, 19, COL_TEXT, T(S_PRINTER));
  tile(t, T_SENSOR, 43, 100, ICON_THERMO, 9, 24, COL_TEXT, T(S_SENSOR));
  s_light_lbl = tile(t, T_LIGHT, 123, 100, ICON_SUN, 26, 26, COL_ORANGE, "");

  // Lingua: la scritta dice anche quella attuale ("Lingua · Italiano" / "Language · English")
  lv_obj_t *lang = ui_button_outline(t, T(S_LANG_BUTTON), COL_LINE, COL_TEXT, 150, 22);
  lv_obj_align(lang, LV_ALIGN_TOP_MID, 0, 157);
  lv_obj_add_event_cb(lang, lang_cb, LV_EVENT_CLICKED, nullptr);

  lv_obj_t *upd = ui_button(t, T(S_UPDATE), COL_BUTTON, 71, 26);
  lv_obj_set_pos(upd, 49, 184);
  lv_obj_add_event_cb(upd, update_cb, LV_EVENT_CLICKED, nullptr);

  lv_obj_t *inf = ui_button_outline(t, T(S_INFO), COL_LINE, COL_TEXT, 66, 26);
  lv_obj_set_pos(inf, 124, 184);
  lv_obj_add_event_cb(inf, info_cb, LV_EVENT_CLICKED, nullptr);

  lv_label_set_text_fmt(s_light_lbl, T(S_LIGHT_FMT), (display_get_brightness() * 100 + 127) / 255);
}

void ui_settings_update(const Model &m) {
  s_m = m;
  lv_obj_set_style_bg_color(s_dot[T_WIFI], m.ip[0] ? COL_OK : COL_RED, 0);
  lv_obj_set_style_bg_color(s_dot[T_PRINTER], m.net == NET_ONLINE ? COL_OK : COL_RED, 0);
  lv_obj_set_style_bg_color(s_dot[T_SENSOR], m.sensor_ok ? COL_OK : COL_RED, 0);
}
