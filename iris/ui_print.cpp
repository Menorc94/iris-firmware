// Schermata 2: STAMPA "a strati" (anteprime iris_2_stampa e iris_2b) e fine stampa (iris_3_fine_stampa)
#include "ui_internal.h"

#define NOZ_W 33
#define NOZ_H 30   // corpo 21 + punta 6 + goccia

// ------------------------------------------------------------------ strati (disegno)
// Strati larghi quanto lo schermo, dal fondo fino a "top": fasce di 7 px con una riga
// più scura e il bordo superiore più chiaro.
struct Layers {
  lv_color_t color;
  int top;
};

static void layers_draw_cb(lv_event_t *e) {
  lv_obj_t *o = (lv_obj_t *)lv_event_get_target(e);
  Layers *s = (Layers *)lv_obj_get_user_data(o);
  if (!s || s->top >= 240) return;
  lv_layer_t *L = lv_event_get_layer(e);
  lv_area_t a;
  lv_obj_get_coords(o, &a);
  lv_draw_rect_dsc_t d;
  lv_draw_rect_dsc_init(&d);
  d.bg_color = s->color;
  lv_area_t r = {a.x1, a.y1 + s->top, a.x2, a.y2};
  lv_draw_rect(L, &d, &r);
  d.bg_color = ui_shade(s->color, 81);
  for (int y = 240 - 7; y > s->top + 3; y -= 7) {
    lv_area_t l = {a.x1, a.y1 + y, a.x2, a.y1 + y + 1};
    lv_draw_rect(L, &d, &l);
  }
  d.bg_color = lv_color_mix(lv_color_white(), s->color, 110);   // bordo superiore chiaro
  lv_area_t t = {a.x1, a.y1 + s->top, a.x2, a.y1 + s->top + 2};
  lv_draw_rect(L, &d, &t);
}

static void layers_free_cb(lv_event_t *e) { lv_free(lv_obj_get_user_data((lv_obj_t *)lv_event_get_target(e))); }

static lv_obj_t *layers_create(lv_obj_t *parent) {
  lv_obj_t *o = lv_obj_create(parent);
  lv_obj_remove_style_all(o);
  lv_obj_set_size(o, 240, 240);
  lv_obj_remove_flag(o, LV_OBJ_FLAG_CLICKABLE);
  Layers *s = (Layers *)lv_malloc_zeroed(sizeof(Layers));
  s->top = 240;
  lv_obj_set_user_data(o, s);
  lv_obj_add_event_cb(o, layers_draw_cb, LV_EVENT_DRAW_MAIN, nullptr);
  lv_obj_add_event_cb(o, layers_free_cb, LV_EVENT_DELETE, nullptr);
  return o;
}

static void layers_set(lv_obj_t *o, lv_color_t c, int top) {
  Layers *s = (Layers *)lv_obj_get_user_data(o);
  if (lv_color_eq(s->color, c) && s->top == top) return;
  s->color = c;
  s->top = top;
  lv_obj_invalidate(o);
}

// ================================================================== schermata stampa
static lv_obj_t *s_layers, *s_nozzle, *s_file_pill, *s_file, *s_pct, *s_layer_pill, *s_layer;
static lv_obj_t *s_info_pill, *s_time_icon, *s_time, *s_noz_t, *s_bed_t;
static bool s_anim = false;   // rimesso a false quando la schermata viene ricreata

static void nozzle_x_cb(void *obj, int32_t v) { lv_obj_set_x((lv_obj_t *)obj, v); }

static void set_anim(bool on) {
  if (on == s_anim) return;
  s_anim = on;
  lv_anim_delete(s_nozzle, nozzle_x_cb);
  if (on) {
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, s_nozzle);
    lv_anim_set_exec_cb(&a, nozzle_x_cb);
    lv_anim_set_values(&a, 56, 152);
    lv_anim_set_duration(&a, 2200);
    lv_anim_set_reverse_duration(&a, 2200);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
    lv_anim_start(&a);
  }
}

static lv_obj_t *nozzle_create(lv_obj_t *parent) {
  lv_obj_t *n = lv_obj_create(parent);
  lv_obj_remove_style_all(n);
  lv_obj_set_size(n, NOZ_W, NOZ_H);
  lv_obj_remove_flag(n, LV_OBJ_FLAG_CLICKABLE);
  ui_box(n, NOZ_W, 21, lv_color_hex(0x6B6B6B), LV_OPA_COVER, 4);
  lv_obj_t *tip = ui_icon(n, ICON_NOZZLE, lv_color_hex(0xD9A441), 14, 7);
  lv_obj_set_pos(tip, (NOZ_W - 14) / 2, 21);
  lv_obj_t *drop = ui_dot(n, 6, lv_color_hex(0xFFE08A));
  lv_obj_set_pos(drop, (NOZ_W - 6) / 2, NOZ_H - 6);
  return n;
}

// Icona + testo vicini (3 px)
static lv_obj_t *group(lv_obj_t *p) {
  lv_obj_t *g = ui_box(p, LV_SIZE_CONTENT, LV_SIZE_CONTENT, COL_BG, LV_OPA_TRANSP);
  lv_obj_set_flex_flow(g, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(g, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(g, 3, 0);
  return g;
}

void ui_print_create(lv_obj_t *tile) {
  s_anim = false;   // schermata (ri)creata: l'ugello nuovo non ha ancora l'animazione
  s_layers = layers_create(tile);
  s_nozzle = nozzle_create(tile);
  lv_obj_add_flag(s_nozzle, LV_OBJ_FLAG_HIDDEN);

  // Nome file più in basso, lontano dal bordo: a y 27 il cerchio è largo ~150 px
  s_file_pill = ui_pill(tile, 27, 23, lv_color_black(), LV_OPA_60, 10);
  s_file = ui_pill_text(s_file_pill, &font_r14, COL_TEXT, "", 118);

  s_pct = ui_outlined(tile, &font_n64, &font_n64o, COL_TEXT, lv_color_black(), "");
  lv_obj_align(s_pct, LV_ALIGN_CENTER, 0, -8);

  s_layer_pill = ui_pill(tile, 143, 23, lv_color_black(), LV_OPA_40, 10);
  s_layer = ui_pill_text(s_layer_pill, &font_r14, COL_TEXT, "", 150);

  // Tempo / ugello / piatto: più in alto, dove il cerchio è largo, con gli spazi stretti
  s_info_pill = ui_pill(tile, 171, 27, lv_color_black(), LV_OPA_60, 9);
  lv_obj_set_style_pad_column(s_info_pill, 9, 0);
  lv_obj_t *g1 = group(s_info_pill), *g2 = group(s_info_pill), *g3 = group(s_info_pill);
  s_time_icon = ui_icon(g1, ICON_CLOCK, COL_TEXT, 13, 13);
  s_time = ui_label(g1, &font_b15, COL_TEXT, "");
  ui_icon(g2, ICON_NOZZLE, COL_ORANGE, 10, 8);
  s_noz_t = ui_label(g2, &font_b15, COL_ORANGE, "");
  ui_icon(g3, ICON_BED, COL_BLUE, 12, 6);
  s_bed_t = ui_label(g3, &font_b15, COL_BLUE, "");
}

void ui_print_update(const Model &m) {
  const PrintInfo &p = m.print;
  bool active = p.state == PS_RUNNING || p.state == PS_PREPARE || p.state == PS_PAUSE;
  bool show = active || p.state == PS_FINISH || p.state == PS_FAILED;

  // Colore reale del filamento in uso
  int s = ui_display_slot(m);
  uint32_t rgb = (s >= 0 && m.slot[s].present) ? m.slot[s].color : 0x5DE0E6;
  lv_color_t c = ui_spool_color(rgb);

  lv_label_set_text_fmt(s_noz_t, "%d°", (int)lroundf(p.nozzle));
  lv_label_set_text_fmt(s_bed_t, "%d°", (int)lroundf(p.bed));

  if (!show) {
    layers_set(s_layers, c, 240);
    lv_obj_add_flag(s_nozzle, LV_OBJ_FLAG_HIDDEN);
    set_anim(false);
    lv_obj_add_flag(s_file_pill, LV_OBJ_FLAG_HIDDEN);
    ui_outlined_set(s_pct, "");
    lv_label_set_text(s_layer, T(m.have_printer_data ? S_NO_PRINT : S_WAIT_PRINTER));
    lv_obj_add_flag(lv_obj_get_parent(s_time), LV_OBJ_FLAG_HIDDEN);
    if (m.have_printer_data) lv_obj_remove_flag(s_info_pill, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(s_info_pill, LV_OBJ_FLAG_HIDDEN);
    return;
  }

  int pct = constrain(p.percent, 0, 100);
  int top = 240 - 240 * pct / 100;
  layers_set(s_layers, c, top);
  lv_obj_remove_flag(s_nozzle, LV_OBJ_FLAG_HIDDEN);
  lv_obj_set_y(s_nozzle, top + 4 - NOZ_H);   // la goccia tocca l'ultimo strato
  if (!s_anim) lv_obj_set_x(s_nozzle, 152);
  set_anim(p.state == PS_RUNNING);

  lv_obj_remove_flag(s_file_pill, LV_OBJ_FLAG_HIDDEN);
  lv_label_set_text(s_file, p.file[0] ? p.file : T(S_PRINT));

  char t[8];
  snprintf(t, sizeof(t), "%d%%", pct);
  ui_outlined_set(s_pct, t);
  ui_outlined_color(s_pct, ui_stroke_for(rgb));

  if (p.state == PS_PREPARE) lv_label_set_text(s_layer, T(S_PREPARING));
  else if (p.state == PS_PAUSE) lv_label_set_text_fmt(s_layer, T(S_PAUSED_FMT), p.layer, p.total_layers);
  else lv_label_set_text_fmt(s_layer, T(S_LAYER_FMT), p.layer, p.total_layers);

  lv_obj_remove_flag(s_info_pill, LV_OBJ_FLAG_HIDDEN);
  lv_obj_remove_flag(lv_obj_get_parent(s_time), LV_OBJ_FLAG_HIDDEN);
  if (p.remaining_min >= 60) lv_label_set_text_fmt(s_time, "%dh%02d", p.remaining_min / 60, p.remaining_min % 60);
  else lv_label_set_text_fmt(s_time, "%dm", p.remaining_min);
}

// ================================================================== fine stampa
static lv_obj_t *s_end = nullptr, *s_end_count;
static lv_timer_t *s_end_timer = nullptr;
static int s_end_left = 0;

static void end_close() {
  if (!s_end) return;
  lv_timer_delete(s_end_timer);
  s_end_timer = nullptr;
  lv_obj_t *o = s_end;
  s_end = nullptr;
  lv_obj_delete_async(o);
  ui_show_clock();
}

void ui_print_end_close() { end_close(); }

static void end_tick_cb(lv_timer_t *) {
  if (--s_end_left <= 0) {
    end_close();
    return;
  }
  lv_label_set_text_fmt(s_end_count, T(S_CLOCK_IN_FMT), s_end_left);
}

static void end_click_cb(lv_event_t *) { end_close(); }

static void confetto_y_cb(void *o, int32_t v) { lv_obj_set_y((lv_obj_t *)o, v); }

void ui_print_end_show(bool ok, uint32_t rgb, float grams, int layers) {
  if (s_end) end_close();
  lv_color_t c = ui_spool_color(rgb);
  bool light = ui_is_light(rgb);

  s_end = lv_obj_create(lv_layer_top());
  lv_obj_remove_style_all(s_end);
  lv_obj_set_size(s_end, 240, 240);
  lv_obj_add_flag(s_end, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(s_end, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_event_cb(s_end, end_click_cb, LV_EVENT_CLICKED, nullptr);
  layers_set(layers_create(s_end), c, 0);

  // Coriandoli che cadono lentamente
  static const uint32_t COLS[] = {0xFAC775, 0x85B7EB, 0xFFFFFF, 0x5DCAA5, 0xFFE08A, 0xF4C0D1};
  for (int i = 0; i < 14; i++) {
    bool round = i % 4 == 3;
    int w = round ? 6 : (i % 2 ? 5 : 9), h = round ? 6 : (i % 2 ? 10 : 5);
    lv_color_t cc = lv_color_hex(COLS[i % 6]);
    if (light && COLS[i % 6] == 0xFFFFFF) cc = lv_color_hex(0x5DE0E6);
    lv_obj_t *k = ui_box(s_end, w, h, cc, LV_OPA_COVER, round ? LV_RADIUS_CIRCLE : 2);
    lv_obj_set_x(k, 30 + (i * 67) % 180);
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, k);
    lv_anim_set_exec_cb(&a, confetto_y_cb);
    lv_anim_set_values(&a, -12, 244);
    int dur = 5000 + (i * 1300) % 4000;
    lv_anim_set_duration(&a, dur);
    lv_anim_set_delay(&a, 0);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_start(&a);
    lv_anim_t *run = lv_anim_get(k, confetto_y_cb);
    if (run) run->act_time = (i * 2371) % dur;   // sparsi lungo la caduta fin da subito
  }

  // Cerchio bianco con spunta (o croce se annullata/fallita)
  lv_obj_t *circ = ui_dot(s_end, 62, lv_color_white());
  lv_obj_align(circ, LV_ALIGN_TOP_MID, 0, 46);
  if (light) {
    lv_obj_set_style_border_width(circ, 2, 0);
    lv_obj_set_style_border_color(circ, ui_stroke_for(rgb), 0);
  }
  lv_obj_t *ic = ui_icon(circ, ok ? ICON_CHECK : ICON_CROSS, ok ? COL_GREEN : COL_RED, 36, 36);
  lv_obj_center(ic);

  lv_obj_t *title = ui_outlined(s_end, &font_b30, &font_b30o, COL_TEXT, ui_stroke_for(rgb),
                                T(ok ? S_FINISHED : S_STOPPED));
  lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 113);

  char g[16], info[40];
  if (grams > 0) {
    ui_format_grams(g, sizeof(g), grams);
    snprintf(info, sizeof(info), T(S_GRAMS_LAYERS_FMT), g, layers);
  } else {
    snprintf(info, sizeof(info), T(S_LAYERS_FMT), layers);
  }
  lv_obj_t *p1 = ui_pill(s_end, 155, 23, lv_color_black(), LV_OPA_40, 12);
  ui_pill_text(p1, &font_r14, COL_TEXT, info, 140);
  lv_obj_t *p2 = ui_pill(s_end, 183, 25, lv_color_black(), LV_OPA_30, 14);
  s_end_count = ui_pill_text(p2, &font_r14, COL_TEXT, "", 120);
  lv_label_set_text_fmt(s_end_count, T(S_CLOCK_IN_FMT), 60);

  s_end_left = 60;
  s_end_timer = lv_timer_create(end_tick_cb, 1000, nullptr);
}
