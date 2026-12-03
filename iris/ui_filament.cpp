// Schermate 3 e 4: BOBINA senza AMS (iris_4_bobina) e AMS (iris_5_ams).
// Stanno nella stessa tile: se l'AMS è collegato si vede solo la vista AMS, altrimenti solo la bobina.
#include "ui_internal.h"

// ------------------------------------------------------------------ vista bobina
// Filamento al massimo fino a r 82: la pastiglia in basso non tocca né il filamento né il cerchio esterno
#define HUB_R      44
#define FIL_MIN_R  50
#define FIL_MAX_R  82

static lv_obj_t *s_spool_view, *s_spool, *s_hub_grams, *s_hub_unit, *s_pill, *s_pill_dot, *s_pill_text;

// ------------------------------------------------------------------ vista AMS
// Blocco compatto: tutto entro ~105 px dal centro (cerchio 120)
#define TRACK_Y  64
#define TRACK_H  96
#define TRACK_W  31
#define FILL_MAX 70   // sopra resta lo spazio per il tipo
#define GRAMS_Y  165
#define NAME_Y   184
struct AmsCol { lv_obj_t *frame, *arrow, *track, *fill, *type, *gpill, *grams; };
static lv_obj_t *s_ams_view, *s_ams_total;
static AmsCol s_col[4];

static void spool_click_cb(lv_event_t *) { spool_flow_correct(SLOT_EXT); }
static void ams_click_cb(lv_event_t *e) { spool_flow_correct((int)(intptr_t)lv_event_get_user_data(e)); }

static void create_spool_view(lv_obj_t *tile) {
  s_spool_view = lv_obj_create(tile);
  ui_clear_style(s_spool_view);
  lv_obj_set_size(s_spool_view, 240, 240);
  lv_obj_add_event_cb(s_spool_view, spool_click_cb, LV_EVENT_CLICKED, nullptr);

  // Cerchio esterno sottile
  lv_obj_t *outer = ui_box(s_spool_view, 228, 228, COL_BG, LV_OPA_TRANSP, LV_RADIUS_CIRCLE);
  lv_obj_set_style_border_width(outer, 4, 0);
  lv_obj_set_style_border_color(outer, COL_LINE, 0);
  lv_obj_center(outer);

  s_spool = ui_spool_draw(s_spool_view, 2 * FIL_MAX_R + 2);
  lv_obj_center(s_spool);

  s_hub_grams = ui_label(s_spool_view, &font_n32, COL_TEXT, "--");
  lv_obj_align(s_hub_grams, LV_ALIGN_CENTER, 0, -7);
  s_hub_unit = ui_label(s_spool_view, &font_r14, COL_DIM, "grammi");
  lv_obj_align(s_hub_unit, LV_ALIGN_CENTER, 0, 17);

  s_pill = ui_pill(s_spool_view, 182, 26, lv_color_black(), LV_OPA_60, 12);
  s_pill_dot = ui_dot(s_pill, 10, COL_DIM);
  s_pill_text = ui_pill_text(s_pill, &font_b15, COL_TEXT, "", 90);
}

static void update_spool_view(const Model &m) {
  const Slot &s = m.slot[SLOT_EXT];
  if (!s.present) {
    ui_spool_draw_set(s_spool, 0, HUB_R, FIL_MIN_R, FIL_MIN_R, false, true);
    lv_label_set_text(s_hub_grams, "--");
    lv_obj_set_style_text_color(s_hub_grams, COL_TEXT, 0);
    lv_label_set_text(s_pill_text, m.have_printer_data ? "nessuna bobina" : "in attesa");
    lv_obj_set_style_text_color(s_pill_text, COL_DIM, 0);
    lv_obj_add_flag(s_pill_dot, LV_OBJ_FLAG_HIDDEN);
    return;
  }
  float ratio = (s.known && s.initial > 0) ? s.grams / s.initial : 1.0f;
  ratio = constrain(ratio, 0.0f, 1.0f);
  int r = FIL_MIN_R + (int)lroundf((FIL_MAX_R - FIL_MIN_R) * ratio);
  ui_spool_draw_set(s_spool, s.color, HUB_R, FIL_MIN_R, r, !s.known, true);

  if (s.known) lv_label_set_text_fmt(s_hub_grams, "%d", (int)lroundf(s.grams));
  else lv_label_set_text(s_hub_grams, "?");
  lv_obj_set_style_text_color(s_hub_grams, s.known && s.grams < CFG_LOW_GRAMS ? COL_RED : COL_TEXT, 0);

  lv_label_set_text_fmt(s_pill_text, "%s %s", s.type, color_name(s.color));
  lv_obj_set_style_text_color(s_pill_text, COL_TEXT, 0);
  lv_obj_set_style_bg_color(s_pill_dot, ui_spool_color(s.color), 0);
  lv_obj_remove_flag(s_pill_dot, LV_OBJ_FLAG_HIDDEN);
}

static void create_ams_view(lv_obj_t *tile) {
  s_ams_view = lv_obj_create(tile);
  ui_clear_style(s_ams_view);
  lv_obj_set_size(s_ams_view, 240, 240);

  lv_obj_t *tp = ui_pill(s_ams_view, 33, 22, COL_PILL, LV_OPA_COVER, 10);
  s_ams_total = ui_pill_text(tp, &font_b15, COL_TEXT, CFG_AMS_NAME, 130);

  for (int i = 0; i < 4; i++) {
    AmsCol &c = s_col[i];
    int cx = 62 + (i * 77) / 2;   // centri a 38,5 px

    c.arrow = ui_icon(s_ams_view, ICON_ARROW_DOWN, COL_TEXT, 11, 7);
    lv_obj_set_pos(c.arrow, cx - 5, TRACK_Y - 11);
    c.frame = ui_box(s_ams_view, TRACK_W + 8, TRACK_H + 8, COL_BG, LV_OPA_TRANSP, (TRACK_W + 8) / 2);
    lv_obj_set_style_border_width(c.frame, 2, 0);
    lv_obj_set_style_border_color(c.frame, COL_TEXT, 0);
    lv_obj_set_pos(c.frame, cx - (TRACK_W + 8) / 2, TRACK_Y - 4);

    c.track = ui_box(s_ams_view, TRACK_W, TRACK_H, COL_TRACK, LV_OPA_COVER, TRACK_W / 2);
    lv_obj_set_pos(c.track, cx - TRACK_W / 2, TRACK_Y);
    lv_obj_add_flag(c.track, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(c.track, ams_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);

    c.fill = ui_box(c.track, TRACK_W - 2, 0, COL_DIM, LV_OPA_COVER, LV_RADIUS_CIRCLE);
    lv_obj_align(c.fill, LV_ALIGN_BOTTOM_MID, 0, -1);

    c.type = ui_label(s_ams_view, &font_b15, COL_TEXT, "--");
    lv_obj_set_width(c.type, TRACK_W);
    lv_obj_set_style_text_align(c.type, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_long_mode(c.type, LV_LABEL_LONG_MODE_CLIP);
    lv_obj_set_pos(c.type, cx - TRACK_W / 2, TRACK_Y + 5);

    c.gpill = ui_box(s_ams_view, LV_SIZE_CONTENT, 18, COL_PILL, LV_OPA_COVER, 9);
    lv_obj_set_style_pad_hor(c.gpill, 5, 0);
    lv_obj_set_style_min_width(c.gpill, 31, 0);
    c.grams = ui_label(c.gpill, &font_b15, COL_TEXT, "");
    lv_obj_center(c.grams);
    lv_obj_align(c.gpill, LV_ALIGN_TOP_LEFT, 0, 0);
    lv_obj_set_pos(c.gpill, cx - 16, GRAMS_Y);   // ricentrato in update

    lv_obj_t *n = ui_label(s_ams_view, &font_r14, COL_DIM, ui_slot_name(i));
    lv_obj_set_width(n, 38);
    lv_obj_set_style_text_align(n, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(n, cx - 19, NAME_Y);
  }
}

// Nome del filamento dentro lo slot, per qualsiasi tipo ("PLA", "PETG-HF", "PLA-CF"...):
// se uno dei nomi non ci sta col font normale, tutti passano al font piccolo (righe uniformi);
// se ancora non ci sta, il nome viene accorciato (senza lasciare "-" o spazi in fondo).
static int text_w(const char *s, const lv_font_t *f) {
  lv_point_t sz;
  lv_text_get_size(&sz, s, f, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
  return sz.x;
}

static void fit_type(char *out, size_t n, const char *type, const lv_font_t *f, int max_w) {
  strlcpy(out, type, n);
  for (size_t len = strlen(out); len > 1 && text_w(out, f) > max_w;) {
    out[--len] = 0;
    while (len > 1 && strchr("- _", out[len - 1])) out[--len] = 0;
  }
}
static void short_grams(char *b, size_t n, float g) {
  if (g >= 1000) {
    snprintf(b, n, "%.1fk", g / 1000.0f);
    for (char *p = b; *p; p++) if (*p == '.') *p = ',';
  } else {
    snprintf(b, n, "%d", (int)lroundf(g));
  }
}

static void update_ams_view(const Model &m) {
  float total = 0;
  bool any = false;
  const int TYPE_W = TRACK_W - 4;   // 2 px di margine per lato
  const lv_font_t *tf = &font_b15;
  for (int i = 0; i < 4; i++)
    if (m.slot[i].present && text_w(m.slot[i].type, &font_b15) > TYPE_W) tf = &font_b12;
  for (int i = 0; i < 4; i++) {
    const Slot &s = m.slot[i];
    AmsCol &c = s_col[i];
    int cx = 62 + (i * 77) / 2;
    bool active = m.active_slot == i;
    if (active) {
      lv_obj_remove_flag(c.frame, LV_OBJ_FLAG_HIDDEN);
      lv_obj_remove_flag(c.arrow, LV_OBJ_FLAG_HIDDEN);
    } else {
      lv_obj_add_flag(c.frame, LV_OBJ_FLAG_HIDDEN);
      lv_obj_add_flag(c.arrow, LV_OBJ_FLAG_HIDDEN);
    }

    if (!s.present) {
      lv_label_set_text(c.type, "--");
      lv_obj_set_style_text_color(c.type, COL_DIM, 0);
      lv_obj_set_height(c.fill, 0);
      lv_obj_add_flag(c.gpill, LV_OBJ_FLAG_HIDDEN);
      continue;
    }
    char ty[16];
    fit_type(ty, sizeof(ty), s.type, tf, TYPE_W);
    lv_obj_set_style_text_font(c.type, tf, 0);
    lv_label_set_text(c.type, ty);
    lv_obj_set_style_text_color(c.type, COL_TEXT, 0);
    float ratio = (s.known && s.initial > 0) ? s.grams / s.initial : 1.0f;
    int h = (int)lroundf(FILL_MAX * constrain(ratio, 0.0f, 1.0f));
    lv_obj_set_height(c.fill, max(h, s.known && s.grams > 0 ? 14 : 0));
    lv_obj_align(c.fill, LV_ALIGN_BOTTOM_MID, 0, -1);
    lv_color_t fc = ui_spool_color(s.color);
    lv_obj_set_style_bg_color(c.fill, s.known ? fc : ui_shade(fc, 45), 0);

    lv_obj_remove_flag(c.gpill, LV_OBJ_FLAG_HIDDEN);
    char g[12] = "?";
    if (s.known) {
      short_grams(g, sizeof(g), s.grams);
      total += s.grams;
      any = true;
    }
    lv_label_set_text(c.grams, g);
    bool low = s.known && s.grams < CFG_LOW_GRAMS;
    lv_obj_set_style_bg_color(c.gpill, low ? COL_RED : COL_PILL, 0);
    lv_obj_update_layout(c.gpill);
    lv_obj_set_x(c.gpill, cx - lv_obj_get_width(c.gpill) / 2);
  }
  if (any) {
    char g[16];
    if (total >= 1000) {
      snprintf(g, sizeof(g), "%.1f kg", total / 1000.0f);
      for (char *p = g; *p; p++) if (*p == '.') *p = ',';
    } else {
      ui_format_grams(g, sizeof(g), total);
    }
    lv_label_set_text_fmt(s_ams_total, CFG_AMS_NAME " · %s", g);
  } else {
    lv_label_set_text(s_ams_total, CFG_AMS_NAME);
  }
}

void ui_filament_create(lv_obj_t *tile) {
  create_spool_view(tile);
  create_ams_view(tile);
  lv_obj_add_flag(s_ams_view, LV_OBJ_FLAG_HIDDEN);
}

void ui_filament_update(const Model &m) {
  if (m.ams_present) {
    lv_obj_add_flag(s_spool_view, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(s_ams_view, LV_OBJ_FLAG_HIDDEN);
    update_ams_view(m);
  } else {
    lv_obj_add_flag(s_ams_view, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(s_spool_view, LV_OBJ_FLAG_HIDDEN);
    update_spool_view(m);
  }
}
