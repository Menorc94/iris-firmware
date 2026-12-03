// Overlay della configurazione:
//   QR       -> QR code per collegarsi all'hotspot + passo in corso
//   CONNECT  -> dati salvati, in attesa della stampante ("Collegamento...")
//   DONE     -> "Collegato" con spunta, poi sparisce e torna l'orologio
#include "ui_internal.h"
#include "net.h"
#include "portal.h"

enum SetupState { SS_NONE, SS_QR, SS_CONNECT, SS_DONE };
static SetupState s_state = SS_NONE;
static lv_obj_t *s_overlay = nullptr, *s_step = nullptr;
static uint32_t s_since = 0;

static void close_cb(lv_event_t *) { net_request_portal(false); }

static lv_obj_t *new_overlay() {
  if (s_overlay) lv_obj_delete(s_overlay);
  s_overlay = lv_obj_create(lv_layer_top());
  lv_obj_remove_style_all(s_overlay);
  lv_obj_set_size(s_overlay, 240, 240);
  lv_obj_set_style_bg_color(s_overlay, COL_BG, 0);
  lv_obj_set_style_bg_opa(s_overlay, LV_OPA_COVER, 0);
  lv_obj_add_flag(s_overlay, LV_OBJ_FLAG_CLICKABLE);   // blocca i tocchi sotto
  s_step = nullptr;
  return s_overlay;
}

// Due pagine con un QR ciascuna:
//   1) collegarsi all'hotspot Iris (QR Wi-Fi)
//   2) aprire http://192.168.4.1 nel browser (Safari/Chrome, non la finestra captive)
static lv_obj_t *s_page[2];
static int s_page_shown = -1;
static int s_last_clients = -1;

static void show_page(int i) {
  s_page_shown = i;
  for (int k = 0; k < 2; k++) {
    if (k == i) lv_obj_remove_flag(s_page[k], LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(s_page[k], LV_OBJ_FLAG_HIDDEN);
  }
}

static void toggle_cb(lv_event_t *) { show_page(1 - s_page_shown); }

static lv_obj_t *qr_page(lv_obj_t *o, const char *title, const char *data, const char *l1, const char *l2) {
  lv_obj_t *p = lv_obj_create(o);
  lv_obj_remove_style_all(p);
  lv_obj_set_size(p, 240, 240);
  lv_obj_remove_flag(p, LV_OBJ_FLAG_CLICKABLE);   // il tocco arriva all'overlay (cambia pagina)

  lv_obj_t *t = ui_label(p, &font_b18, COL_TEXT, title);
  lv_obj_align(t, LV_ALIGN_TOP_MID, 0, 18);

  // QR su sfondo bianco (serve il margine chiaro per la lettura)
  lv_obj_t *box = lv_obj_create(p);
  lv_obj_remove_style_all(box);
  lv_obj_set_size(box, 112, 112);
  lv_obj_align(box, LV_ALIGN_TOP_MID, 0, 40);
  lv_obj_set_style_bg_color(box, lv_color_white(), 0);
  lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(box, 6, 0);
  lv_obj_remove_flag(box, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_t *qr = lv_qrcode_create(box);
  lv_qrcode_set_size(qr, 100);
  lv_qrcode_set_dark_color(qr, lv_color_black());
  lv_qrcode_set_light_color(qr, lv_color_white());
  lv_obj_center(qr);
  lv_obj_remove_flag(qr, LV_OBJ_FLAG_CLICKABLE);
  lv_qrcode_update(qr, data, strlen(data));

  lv_obj_t *a = ui_label(p, &font_r14, COL_DIM, l1);
  lv_obj_align(a, LV_ALIGN_TOP_MID, 0, 158);
  lv_obj_t *b = ui_label(p, &font_b15, COL_TEXT, l2);
  lv_obj_align(b, LV_ALIGN_TOP_MID, 0, 177);
  return p;
}

static bool s_configured = false;

void ui_setup_show(bool configured) {
  s_configured = configured;
  lv_obj_t *o = new_overlay();
  s_state = SS_QR;
  lv_obj_add_event_cb(o, toggle_cb, LV_EVENT_CLICKED, nullptr);

  char wifi[96], pw[32], t1[48];
  snprintf(wifi, sizeof(wifi), "WIFI:T:WPA;S:%s;P:%s;;", CFG_AP_SSID, portal_ap_password());
  snprintf(pw, sizeof(pw), T(S_PASSWORD_FMT), portal_ap_password());
  snprintf(t1, sizeof(t1), T(S_SETUP_STEP1_FMT), CFG_AP_SSID);
  s_page[0] = qr_page(o, t1, wifi, T(S_SETUP_JOIN), pw);
  s_page[1] = qr_page(o, T(S_SETUP_STEP2), "http://192.168.4.1", T(S_SETUP_BROWSER), "192.168.4.1");

  // Riga di stato comune (passo della configurazione)
  s_step = ui_label(o, &font_r14, COL_ACCENT, T(S_TAP_OTHER_QR));
  lv_obj_set_width(s_step, 150);
  lv_obj_set_style_text_align(s_step, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(s_step, LV_LABEL_LONG_MODE_SCROLL_CIRCULAR);
  lv_obj_align(s_step, LV_ALIGN_TOP_MID, 0, 196);

  s_last_clients = -1;
  show_page(0);

  if (configured) {
    lv_obj_t *x = lv_button_create(o);
    lv_obj_set_size(x, 30, 30);
    lv_obj_set_pos(x, 182, 40);
    lv_obj_set_style_radius(x, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(x, COL_LINE, 0);
    lv_obj_set_style_shadow_width(x, 0, 0);
    lv_obj_t *xl = ui_icon(x, ICON_CROSS, COL_TEXT, 18, 18);
    lv_obj_center(xl);
    lv_obj_add_event_cb(x, close_cb, LV_EVENT_CLICKED, nullptr);
  }
}

// Dati salvati dal telefono: aspetta che la stampante risponda
void ui_setup_saved() {
  lv_obj_t *o = new_overlay();
  s_state = SS_CONNECT;
  s_since = millis();
  lv_obj_t *sp = lv_spinner_create(o);
  lv_obj_set_size(sp, 70, 70);
  lv_obj_align(sp, LV_ALIGN_CENTER, 0, -22);
  lv_obj_set_style_arc_color(sp, COL_LINE, LV_PART_MAIN);
  lv_obj_set_style_arc_color(sp, COL_ACCENT, LV_PART_INDICATOR);
  lv_obj_set_style_arc_width(sp, 6, LV_PART_MAIN);
  lv_obj_set_style_arc_width(sp, 6, LV_PART_INDICATOR);
  lv_obj_t *l = ui_label(o, &font_b18, COL_TEXT, T(S_CONNECTING));
  lv_obj_align(l, LV_ALIGN_CENTER, 0, 42);
  s_step = ui_label(o, &font_r14, COL_DIM, "");
  lv_obj_set_width(s_step, 170);
  lv_obj_set_style_text_align(s_step, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(s_step, LV_LABEL_LONG_MODE_WRAP);
  lv_obj_align(s_step, LV_ALIGN_CENTER, 0, 72);
}

static void done_timer_cb(lv_timer_t *t) {
  lv_timer_delete(t);
  if (s_state != SS_DONE) return;
  ui_show_clock();
  lv_obj_fade_out(s_overlay, 400, 0);
  lv_obj_delete_delayed(s_overlay, 450);
  s_overlay = nullptr;
  s_step = nullptr;
  s_state = SS_NONE;
}

static void show_done() {
  lv_obj_t *o = new_overlay();
  s_state = SS_DONE;
  lv_obj_t *c = lv_obj_create(o);
  lv_obj_remove_style_all(c);
  lv_obj_set_size(c, 86, 86);
  lv_obj_align(c, LV_ALIGN_CENTER, 0, -24);
  lv_obj_set_style_radius(c, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_opa(c, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(c, COL_GREEN, 0);
  lv_obj_set_style_shadow_width(c, 30, 0);
  lv_obj_set_style_shadow_color(c, COL_GREEN, 0);
  lv_obj_set_style_shadow_opa(c, LV_OPA_60, 0);
  lv_obj_t *ok = ui_icon(c, ICON_CHECK, lv_color_white(), 54, 54);
  lv_obj_center(ok);
  lv_obj_t *l = ui_label(o, &font_b26, COL_TEXT, T(S_CONNECTED));
  lv_obj_align(l, LV_ALIGN_CENTER, 0, 46);
  lv_obj_fade_in(o, 250, 0);
  lv_timer_create(done_timer_cb, 2500, nullptr);
}

static void error_ok_cb(lv_event_t *) {
  ui_setup_hide();
  ui_show_clock();
}

static void show_error(const char *msg) {
  lv_obj_t *o = new_overlay();
  s_state = SS_DONE;   // nessun altro aggiornamento automatico
  lv_obj_t *t = ui_label(o, &font_b18, COL_RED, T(S_NOT_CONNECTED));
  lv_obj_align(t, LV_ALIGN_CENTER, 0, -50);
  lv_obj_t *l = ui_label(o, &font_r14, COL_SOFT, msg);
  lv_obj_set_width(l, 180);
  lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_WRAP);
  lv_obj_align(l, LV_ALIGN_CENTER, 0, -6);
  lv_obj_t *b = ui_button(o, T(S_OK), COL_GREEN, 80, 29);
  lv_obj_align(b, LV_ALIGN_CENTER, 0, 52);
  lv_obj_add_event_cb(b, error_ok_cb, LV_EVENT_CLICKED, nullptr);
}

void ui_setup_update(const Model &m) {
  if (s_state == SS_QR) {
    // Telefono appena collegato all'hotspot -> mostra il QR della pagina; scollegato -> QR Wi-Fi
    int c = m.ap_clients > 0 ? 1 : 0;
    if (c != s_last_clients) {
      s_last_clients = c;
      show_page(c);
    }
    if (s_step && m.setup_msg[0]) lv_label_set_text(s_step, m.setup_msg);
  }
  if (s_state != SS_CONNECT) return;
  if (s_step) lv_label_set_text(s_step, m.net_msg);
  if (m.net == NET_ONLINE) show_done();
  else if (millis() - s_since > 60000) show_error(m.net_msg[0] ? m.net_msg : T(S_PRINTER_SILENT));
}

void ui_setup_hide() {
  // Durante "Collegamento..." / "Collegato" l'overlay lo chiude la sua sequenza
  if (s_state == SS_CONNECT) return;
  if (s_overlay) {
    lv_obj_delete(s_overlay);
    s_overlay = nullptr;
    s_step = nullptr;
  }
  s_state = SS_NONE;
}

// Cambio lingua mentre si configura dal telefono: ridisegna i QR con le scritte nuove
void ui_setup_relang() {
  if (s_state == SS_QR) ui_setup_show(s_configured);
}