// Schermata 1: OROLOGIO (anteprima iris_1_orologio)
#include "ui_internal.h"
#include <sys/time.h>
#include <time.h>

static lv_obj_t *s_sec_arc, *s_spool_arc;
static lv_obj_t *s_date, *s_time, *s_temp, *s_hum, *s_spool_pill, *s_spool_dot, *s_spool;

static int s_last_min = -1;   // -1: ridisegna ora e data (anche dopo il cambio lingua)

static lv_obj_t *ring(lv_obj_t *parent, int size, int width, lv_color_t track) {
  lv_obj_t *a = lv_arc_create(parent);
  lv_obj_set_size(a, size, size);
  lv_obj_center(a);
  lv_arc_set_rotation(a, 270);
  lv_arc_set_bg_angles(a, 0, 360);
  lv_obj_remove_style(a, nullptr, LV_PART_KNOB);
  lv_obj_remove_flag(a, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_pad_all(a, 0, 0);
  lv_obj_set_style_arc_width(a, width, LV_PART_MAIN);
  lv_obj_set_style_arc_width(a, width, LV_PART_INDICATOR);
  lv_obj_set_style_arc_color(a, track, LV_PART_MAIN);
  lv_obj_set_style_arc_rounded(a, true, LV_PART_INDICATOR);
  return a;
}

// Ogni 100 ms: anello dei secondi fluido + ora/data
static void tick_cb(lv_timer_t *) {
  struct timeval tv;
  gettimeofday(&tv, nullptr);
  struct tm t;
  localtime_r(&tv.tv_sec, &t);
  lv_arc_set_value(s_sec_arc, t.tm_sec * 10 + tv.tv_usec / 100000);   // 0..599

  if (t.tm_min != s_last_min) {
    s_last_min = t.tm_min;
    lv_label_set_text_fmt(s_time, "%02d:%02d", t.tm_hour, t.tm_min);
    // "mer 3 dic" / "Wed 3 Dec"
    lv_label_set_text_fmt(s_date, "%s %d %s", T(S_DAY_0 + t.tm_wday), t.tm_mday, T(S_MON_0 + t.tm_mon));
  }
}

static lv_obj_t *env_pill(lv_obj_t *tile, int x, UiIcon icon, int iw, int ih, lv_color_t c, lv_obj_t **label) {
  lv_obj_t *p = ui_pill(tile, 125, 24, COL_PILL);
  lv_obj_set_width(p, 64);
  lv_obj_align(p, LV_ALIGN_TOP_LEFT, x, 125);
  ui_icon(p, icon, c, iw, ih);
  *label = ui_label(p, &font_b15, c, "--");
  return p;
}

void ui_clock_create(lv_obj_t *tile) {
  // Anello ciano dei secondi sul bordo, con il pallino bianco in testa
  s_sec_arc = ring(tile, 226, 4, COL_TRACK2);
  lv_arc_set_range(s_sec_arc, 0, 599);
  lv_obj_set_style_arc_color(s_sec_arc, COL_CYAN, LV_PART_INDICATOR);
  lv_obj_set_style_bg_color(s_sec_arc, lv_color_white(), LV_PART_KNOB);
  lv_obj_set_style_bg_opa(s_sec_arc, LV_OPA_COVER, LV_PART_KNOB);
  lv_obj_set_style_radius(s_sec_arc, LV_RADIUS_CIRCLE, LV_PART_KNOB);
  lv_obj_set_style_pad_all(s_sec_arc, 3, LV_PART_KNOB);

  // Anello della bobina attiva, nel colore del filamento: si accorcia coi grammi
  s_spool_arc = ring(tile, 200, 8, COL_TRACK);
  lv_arc_set_range(s_spool_arc, 0, 1000);
  lv_arc_set_value(s_spool_arc, 0);

  // Tutto dentro l'anello della bobina (raggio interno 92) con qualche pixel di margine
  lv_obj_t *dp = ui_pill(tile, 46, 23, COL_PILL, LV_OPA_COVER, 12);
  s_date = ui_label(dp, &font_r14, COL_SOFT, "");

  s_time = ui_label(tile, &font_n54, COL_TEXT, "--:--");
  lv_obj_align(s_time, LV_ALIGN_CENTER, 0, -22);

  env_pill(tile, 53, ICON_THERMO, 7, 15, COL_ORANGE, &s_temp);
  env_pill(tile, 123, ICON_DROP, 10, 14, COL_BLUE, &s_hum);

  s_spool_pill = ui_pill(tile, 154, 24, COL_PILL, LV_OPA_COVER, 11);
  s_spool_dot = ui_dot(s_spool_pill, 10, COL_DIM);
  s_spool = ui_pill_text(s_spool_pill, &font_b15, COL_TEXT, "", 88);
  lv_obj_add_flag(s_spool_pill, LV_OBJ_FLAG_HIDDEN);

  s_last_min = -1;
  tick_cb(nullptr);
  static lv_timer_t *timer = nullptr;   // uno solo, anche se le schermate vengono ricreate
  if (!timer) timer = lv_timer_create(tick_cb, 100, nullptr);
}

void ui_clock_update(const Model &m) {
  // Temperatura e umidità della stanza ("--" se il sensore manca)
  if (isnan(m.temp)) lv_label_set_text(s_temp, "--");
  else lv_label_set_text_fmt(s_temp, "%d°", (int)lroundf(m.temp));
  if (isnan(m.hum)) lv_label_set_text(s_hum, "--");
  else lv_label_set_text_fmt(s_hum, "%d%%", (int)lroundf(m.hum));

  // Bobina attiva
  int s = ui_display_slot(m);
  const Slot *sl = (s >= 0) ? &m.slot[s] : nullptr;
  if (sl && sl->present) {
    char g[16] = "? g";
    if (sl->known) ui_format_grams(g, sizeof(g), sl->grams);
    lv_label_set_text_fmt(s_spool, "%s · %s", sl->type, g);
    bool low = sl->known && sl->grams < CFG_LOW_GRAMS;
    lv_obj_set_style_text_color(s_spool, low ? COL_RED : COL_TEXT, 0);
    lv_obj_set_style_bg_color(s_spool_dot, ui_spool_color(sl->color), 0);
    lv_obj_remove_flag(s_spool_dot, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(s_spool_pill, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_style_arc_color(s_spool_arc, ui_spool_color(sl->color), LV_PART_INDICATOR);
    int v = (sl->known && sl->initial > 0) ? (int)(sl->grams * 1000 / sl->initial) : 0;
    lv_arc_set_value(s_spool_arc, constrain(v, 0, 1000));
  } else {
    lv_label_set_text(s_spool, T(S_NO_SPOOL));
    lv_obj_set_style_text_color(s_spool, COL_DIM, 0);
    lv_obj_add_flag(s_spool_dot, LV_OBJ_FLAG_HIDDEN);
    if (m.have_printer_data) lv_obj_remove_flag(s_spool_pill, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(s_spool_pill, LV_OBJ_FLAG_HIDDEN);
    lv_arc_set_value(s_spool_arc, 0);
  }
}
