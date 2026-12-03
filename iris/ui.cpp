#include "ui.h"
#include "ui_internal.h"
#include "archive.h"
#include "sensor.h"

enum { TILE_CLOCK, TILE_PRINT, TILE_FILAMENT, TILE_ARCHIVE, TILE_SETTINGS, TILE_N };

static lv_obj_t *s_tv;
static uint32_t s_rev = 0, s_arch_rev = 0;

// ================================================================== aiuti
void ui_clear_style(lv_obj_t *o) {
  lv_obj_set_style_bg_opa(o, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(o, 0, 0);
  lv_obj_set_style_pad_all(o, 0, 0);
  lv_obj_set_style_radius(o, 0, 0);
  lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
}

lv_obj_t *ui_label(lv_obj_t *parent, const lv_font_t *font, lv_color_t color, const char *text) {
  lv_obj_t *l = lv_label_create(parent);
  lv_obj_set_style_text_font(l, font, 0);
  lv_obj_set_style_text_color(l, color, 0);
  lv_label_set_text(l, text);
  return l;
}

lv_obj_t *ui_box(lv_obj_t *parent, int w, int h, lv_color_t bg, lv_opa_t opa, int radius) {
  lv_obj_t *b = lv_obj_create(parent);
  lv_obj_remove_style_all(b);
  lv_obj_set_size(b, w, h);
  lv_obj_set_style_bg_color(b, bg, 0);
  lv_obj_set_style_bg_opa(b, opa, 0);
  lv_obj_set_style_radius(b, radius, 0);
  lv_obj_remove_flag(b, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(b, LV_OBJ_FLAG_SCROLLABLE);
  return b;
}

lv_obj_t *ui_dot(lv_obj_t *parent, int d, lv_color_t c) { return ui_box(parent, d, d, c, LV_OPA_COVER, LV_RADIUS_CIRCLE); }

lv_obj_t *ui_pill(lv_obj_t *parent, int y, int h, lv_color_t bg, lv_opa_t opa, int pad) {
  lv_obj_t *p = ui_box(parent, LV_SIZE_CONTENT, h, bg, opa, h / 2);
  lv_obj_set_style_pad_hor(p, pad, 0);
  lv_obj_set_style_pad_column(p, 6, 0);
  lv_obj_set_flex_flow(p, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(p, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_align(p, LV_ALIGN_TOP_MID, 0, y);
  return p;
}

lv_obj_t *ui_pill_text(lv_obj_t *pill, const lv_font_t *font, lv_color_t color, const char *text, int max_w) {
  lv_obj_t *l = ui_label(pill, font, color, text);
  lv_obj_set_style_max_width(l, max_w, 0);
  lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_SCROLL_CIRCULAR);
  return l;
}

lv_obj_t *ui_button(lv_obj_t *parent, const char *text, lv_color_t bg, int w, int h) {
  lv_obj_t *b = lv_button_create(parent);
  lv_obj_set_size(b, w, h);
  lv_obj_set_style_bg_color(b, bg, 0);
  lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(b, h / 2, 0);
  lv_obj_set_style_shadow_width(b, 0, 0);
  lv_obj_set_style_pad_all(b, 0, 0);
  lv_obj_set_style_bg_color(b, lv_color_lighten(bg, 40), LV_STATE_PRESSED);
  lv_obj_t *l = ui_label(b, &font_b15, COL_TEXT, text);
  lv_obj_center(l);
  return b;
}

lv_obj_t *ui_button_outline(lv_obj_t *parent, const char *text, lv_color_t border, lv_color_t text_color, int w, int h) {
  lv_obj_t *b = ui_button(parent, text, COL_BG, w, h);
  lv_obj_set_style_border_width(b, 2, 0);
  lv_obj_set_style_border_color(b, border, 0);
  lv_obj_set_style_bg_color(b, ui_shade(border, 30), LV_STATE_PRESSED);
  lv_obj_set_style_text_color(lv_obj_get_child(b, 0), text_color, 0);
  return b;
}

// ------------------------------------------------------------------ testo con contorno
static void ext_draw_cb(lv_event_t *e) { lv_event_set_ext_draw_size(e, 8); }

lv_obj_t *ui_outlined(lv_obj_t *parent, const lv_font_t *font, const lv_font_t *outline, lv_color_t fill,
                      lv_color_t stroke, const char *text) {
  lv_obj_t *c = lv_obj_create(parent);
  lv_obj_remove_style_all(c);
  lv_obj_set_size(c, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
  lv_obj_remove_flag(c, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(c, ext_draw_cb, LV_EVENT_REFR_EXT_DRAW_SIZE, nullptr);
  lv_obj_t *o = ui_label(c, outline, stroke, text);   // sotto
  lv_obj_t *f = ui_label(c, font, fill, text);        // sopra, stessa posizione
  for (lv_obj_t *l : {o, f}) lv_obj_add_event_cb(l, ext_draw_cb, LV_EVENT_REFR_EXT_DRAW_SIZE, nullptr);
  return c;
}

void ui_outlined_set(lv_obj_t *c, const char *text) {
  for (int i = 0; i < 2; i++) lv_label_set_text(lv_obj_get_child(c, i), text);
}

void ui_outlined_color(lv_obj_t *c, lv_color_t stroke) {
  lv_obj_set_style_text_color(lv_obj_get_child(c, 0), stroke, 0);
}

// ------------------------------------------------------------------ colori
lv_color_t ui_spool_color(uint32_t rgb) {
  lv_color_t c = lv_color_hex(rgb);
  // Filamento nero: appena schiarito, altrimenti sparisce sullo sfondo scuro
  if (lv_color_brightness(c) < 40) c = lv_color_hex(0x3A3D44);
  return c;
}

lv_color_t ui_shade(lv_color_t c, int pct) {
  return lv_color_make(c.red * pct / 100, c.green * pct / 100, c.blue * pct / 100);
}

bool ui_is_light(uint32_t rgb) {
  int r = (rgb >> 16) & 0xFF, g = (rgb >> 8) & 0xFF, b = rgb & 0xFF;
  return (r * 299 + g * 587 + b * 114) / 1000 >= 160;   // luminosità percepita
}

lv_color_t ui_stroke_for(uint32_t rgb) {
  // Filamenti chiari: contorno quasi nero. Scuri: lo stesso colore molto scurito.
  return ui_is_light(rgb) ? lv_color_hex(0x2A2B2E) : ui_shade(ui_spool_color(rgb), 45);
}

int ui_display_slot(const Model &m) {
  if (!m.ams_present) return SLOT_EXT;
  if (m.active_slot >= 0 && m.active_slot < 4) return m.active_slot;
  if (m.active_slot == SLOT_EXT) return SLOT_EXT;
  return -1;
}

const char *ui_slot_name(int s) {
  static const char *n[] = {"A1", "A2", "A3", "A4"};
  if (s == SLOT_EXT) return T(S_EXTERNAL);
  return (s >= 0 && s < 4) ? n[s] : "?";
}

void ui_format_grams(char *buf, size_t n, float g) {
  if (g >= 10000) snprintf(buf, n, "%.1f kg", g / 1000.0f);
  else snprintf(buf, n, "%d g", (int)lroundf(g));
  for (char *p = buf; *p; p++) if (*p == '.') *p = ',';
}

void ui_capitalize(char *s) {
  if (s[0] >= 'a' && s[0] <= 'z') s[0] -= 32;
}

// ================================================================== icone disegnate
static void line(lv_layer_t *layer, lv_color_t c, int w, float x1, float y1, float x2, float y2) {
  lv_draw_line_dsc_t d;
  lv_draw_line_dsc_init(&d);
  d.color = c;
  d.width = w;
  d.round_start = d.round_end = 1;
  d.p1.x = x1; d.p1.y = y1; d.p2.x = x2; d.p2.y = y2;
  lv_draw_line(layer, &d);
}

static void disc(lv_layer_t *layer, lv_color_t c, float cx, float cy, float r) {
  lv_draw_rect_dsc_t d;
  lv_draw_rect_dsc_init(&d);
  d.bg_color = c;
  d.radius = LV_RADIUS_CIRCLE;
  lv_area_t a = {(int32_t)lroundf(cx - r), (int32_t)lroundf(cy - r), (int32_t)lroundf(cx + r) - 1, (int32_t)lroundf(cy + r) - 1};
  lv_draw_rect(layer, &d, &a);
}

static void arc(lv_layer_t *layer, lv_color_t c, int w, int cx, int cy, int r, int a1, int a2) {
  lv_draw_arc_dsc_t d;
  lv_draw_arc_dsc_init(&d);
  d.color = c;
  d.width = w;
  d.center.x = cx;
  d.center.y = cy;
  d.radius = r;
  d.start_angle = a1;
  d.end_angle = a2;
  d.rounded = 1;
  lv_draw_arc(layer, &d);
}

static void tri(lv_layer_t *layer, lv_color_t c, float ax, float ay, float bx, float by, float cx, float cy) {
  lv_draw_triangle_dsc_t d;
  lv_draw_triangle_dsc_init(&d);
  d.color = c;
  d.p[0].x = ax; d.p[0].y = ay;
  d.p[1].x = bx; d.p[1].y = by;
  d.p[2].x = cx; d.p[2].y = cy;
  lv_draw_triangle(layer, &d);
}

static void icon_draw_cb(lv_event_t *e) {
  lv_obj_t *o = (lv_obj_t *)lv_event_get_target(e);
  lv_layer_t *L = lv_event_get_layer(e);
  UiIcon type = (UiIcon)(intptr_t)lv_obj_get_user_data(o);
  lv_color_t c = lv_obj_get_style_text_color(o, LV_PART_MAIN);
  lv_area_t a;
  lv_obj_get_coords(o, &a);
  float x = a.x1, y = a.y1, w = lv_area_get_width(&a), h = lv_area_get_height(&a);
  float cx = x + w / 2, cy = y + h / 2;
  switch (type) {
    case ICON_THERMO:
      line(L, c, (int)(w * 0.34f), cx, y + w * 0.17f, cx, y + h - w * 0.5f);
      disc(L, c, cx, y + h - w * 0.4f, w * 0.4f);
      break;
    case ICON_DROP: {
      float r = w / 2, ccy = y + h - r;
      tri(L, c, cx, y, x + w * 0.06f, ccy - r * 0.35f, x + w * 0.94f, ccy - r * 0.35f);
      disc(L, c, cx, ccy, r);
      break;
    }
    case ICON_CLOCK: {
      int r = (int)(w / 2) - 1;
      arc(L, c, 2, (int)cx, (int)cy, r, 0, 360);
      line(L, c, 2, cx, cy, cx, cy - r * 0.55f);
      line(L, c, 2, cx, cy, cx + r * 0.45f, cy + r * 0.2f);
      break;
    }
    case ICON_NOZZLE:
    case ICON_ARROW_DOWN: tri(L, c, x, y, x + w, y, cx, y + h); break;
    case ICON_BED: {
      lv_draw_rect_dsc_t d;
      lv_draw_rect_dsc_init(&d);
      d.bg_color = c;
      d.radius = LV_RADIUS_CIRCLE;
      lv_draw_rect(L, &d, &a);
      break;
    }
    case ICON_WIFI: {
      int bx = (int)cx, by = (int)(y + h - 2);
      arc(L, c, 3, bx, by, (int)(h * 0.95f), 225, 315);
      arc(L, c, 3, bx, by, (int)(h * 0.58f), 225, 315);
      disc(L, c, cx, by, 2.5f);
      break;
    }
    case ICON_PRINTER: {
      lv_draw_rect_dsc_t d;
      lv_draw_rect_dsc_init(&d);
      d.bg_opa = LV_OPA_TRANSP;
      d.border_color = c;
      d.border_width = 2;
      d.radius = 5;
      lv_draw_rect(L, &d, &a);
      line(L, c, 2, x + w * 0.28f, y + h * 0.68f, x + w * 0.72f, y + h * 0.68f);
      break;
    }
    case ICON_SUN: {
      disc(L, c, cx, cy, w * 0.24f);
      float r1 = w * 0.36f, r2 = w * 0.48f;
      line(L, c, 2, cx, cy - r1, cx, cy - r2);
      line(L, c, 2, cx, cy + r1, cx, cy + r2);
      line(L, c, 2, cx - r1, cy, cx - r2, cy);
      line(L, c, 2, cx + r1, cy, cx + r2, cy);
      break;
    }
    case ICON_CHECK: {
      int t = (int)(w * 0.15f);
      line(L, c, t, x + w * 0.2f, y + h * 0.52f, x + w * 0.42f, y + h * 0.72f);
      line(L, c, t, x + w * 0.42f, y + h * 0.72f, x + w * 0.8f, y + h * 0.3f);
      break;
    }
    case ICON_CROSS: {
      int t = (int)(w * 0.15f);
      line(L, c, t, x + w * 0.25f, y + h * 0.25f, x + w * 0.75f, y + h * 0.75f);
      line(L, c, t, x + w * 0.75f, y + h * 0.25f, x + w * 0.25f, y + h * 0.75f);
      break;
    }
    case ICON_MINUS: line(L, c, 3, x + w * 0.25f, cy, x + w * 0.75f, cy); break;
    case ICON_PLUS:
      line(L, c, 3, x + w * 0.25f, cy, x + w * 0.75f, cy);
      line(L, c, 3, cx, y + h * 0.25f, cx, y + h * 0.75f);
      break;
  }
}

lv_obj_t *ui_icon(lv_obj_t *parent, UiIcon icon, lv_color_t color, int w, int h) {
  lv_obj_t *o = lv_obj_create(parent);
  lv_obj_remove_style_all(o);
  lv_obj_set_size(o, w, h);
  lv_obj_remove_flag(o, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_text_color(o, color, 0);
  lv_obj_set_user_data(o, (void *)(intptr_t)icon);
  lv_obj_add_event_cb(o, icon_draw_cb, LV_EVENT_DRAW_MAIN, nullptr);
  return o;
}

void ui_icon_set(lv_obj_t *o, UiIcon type) {
  lv_obj_set_user_data(o, (void *)(intptr_t)type);
  lv_obj_invalidate(o);
}

// ================================================================== bobina vista dall'alto
struct SpoolDraw {
  lv_color_t color;
  int hub_r, fil_min_r, fil_r;
  bool faded, holes;
};

static void spool_draw_cb(lv_event_t *e) {
  lv_obj_t *o = (lv_obj_t *)lv_event_get_target(e);
  SpoolDraw *s = (SpoolDraw *)lv_obj_get_user_data(o);
  if (!s) return;
  lv_layer_t *L = lv_event_get_layer(e);
  lv_area_t a;
  lv_obj_get_coords(o, &a);
  float cx = (a.x1 + a.x2 + 1) / 2.0f, cy = (a.y1 + a.y2 + 1) / 2.0f;
  // Filamento avvolto: fasce di 4 px alternate chiaro/scuro, dall'esterno verso l'interno
  lv_color_t dark = ui_shade(s->color, 81);
  lv_color_t c1 = s->faded ? ui_shade(s->color, 45) : s->color, c2 = s->faded ? ui_shade(dark, 45) : dark;
  int band = 0;
  for (int r = s->fil_r; r > s->fil_min_r; r -= 4, band++) disc(L, band % 2 ? c1 : c2, cx, cy, r);
  if (s->fil_r > s->fil_min_r) disc(L, COL_BG, cx, cy, s->fil_min_r);   // spazio tra filamento e mozzo
  disc(L, s->holes ? COL_CARD : COL_BG, cx, cy, s->hub_r);
  if (s->holes) {
    float d = s->hub_r * 0.74f, hr = s->hub_r * 0.08f + 1.5f;
    disc(L, COL_BG, cx, cy - d, hr);
    disc(L, COL_BG, cx, cy + d, hr);
    disc(L, COL_BG, cx - d, cy, hr);
    disc(L, COL_BG, cx + d, cy, hr);
  }
}

static void spool_free_cb(lv_event_t *e) {
  lv_obj_t *o = (lv_obj_t *)lv_event_get_target(e);
  lv_free(lv_obj_get_user_data(o));
}

lv_obj_t *ui_spool_draw(lv_obj_t *parent, int size) {
  lv_obj_t *o = lv_obj_create(parent);
  lv_obj_remove_style_all(o);
  lv_obj_set_size(o, size, size);
  lv_obj_remove_flag(o, LV_OBJ_FLAG_CLICKABLE);
  SpoolDraw *s = (SpoolDraw *)lv_malloc_zeroed(sizeof(SpoolDraw));
  lv_obj_set_user_data(o, s);
  lv_obj_add_event_cb(o, spool_draw_cb, LV_EVENT_DRAW_MAIN, nullptr);
  lv_obj_add_event_cb(o, spool_free_cb, LV_EVENT_DELETE, nullptr);
  return o;
}

void ui_spool_draw_set(lv_obj_t *o, uint32_t rgb, int hub_r, int fil_min_r, int fil_r, bool faded, bool holes) {
  SpoolDraw *s = (SpoolDraw *)lv_obj_get_user_data(o);
  lv_color_t c = ui_spool_color(rgb);
  if (lv_color_eq(s->color, c) && s->hub_r == hub_r && s->fil_min_r == fil_min_r && s->fil_r == fil_r &&
      s->faded == faded && s->holes == holes)
    return;
  *s = {c, hub_r, fil_min_r, fil_r, faded, holes};
  lv_obj_invalidate(o);
}

// ================================================================== tileview
void ui_show_tile(int idx) { lv_tileview_set_tile_by_index(s_tv, idx, 0, LV_ANIM_OFF); }
void ui_show_clock() { ui_show_tile(TILE_CLOCK); }
bool ui_clock_visible() {
  if (!s_tv || ui_active_tile() != TILE_CLOCK) return false;
  lv_obj_t *top = lv_layer_top();   // finestre, benvenuto, configurazione: solo quelle visibili
  for (uint32_t i = 0; i < lv_obj_get_child_count(top); i++)
    if (!lv_obj_has_flag(lv_obj_get_child(top, i), LV_OBJ_FLAG_HIDDEN)) return false;
  return true;
}
int ui_active_tile() { return lv_obj_get_index(lv_tileview_get_tile_active(s_tv)); }

static void build_tiles(int start_tile) {
  s_tv = lv_tileview_create(lv_screen_active());
  lv_obj_set_style_bg_color(s_tv, COL_BG, 0);
  lv_obj_set_scrollbar_mode(s_tv, LV_SCROLLBAR_MODE_OFF);
  lv_obj_t *tiles[TILE_N];
  for (int i = 0; i < TILE_N; i++) {
    lv_dir_t dir = (lv_dir_t)((i > 0 ? LV_DIR_LEFT : 0) | (i < TILE_N - 1 ? LV_DIR_RIGHT : 0));
    tiles[i] = lv_tileview_add_tile(s_tv, i, 0, dir);
    lv_obj_remove_flag(tiles[i], LV_OBJ_FLAG_SCROLLABLE);
  }
  lv_obj_add_event_cb(s_tv, [](lv_event_t *) { Serial.printf("[ui] schermata %d\n", ui_active_tile()); }, LV_EVENT_VALUE_CHANGED, nullptr);
  ui_clock_create(tiles[TILE_CLOCK]);
  ui_print_create(tiles[TILE_PRINT]);
  ui_filament_create(tiles[TILE_FILAMENT]);
  ui_archive_create(tiles[TILE_ARCHIVE]);
  ui_settings_create(tiles[TILE_SETTINGS]);
  lv_tileview_set_tile_by_index(s_tv, start_tile, 0, LV_ANIM_OFF);
}

void ui_init(bool first_boot) {
  lv_obj_t *scr = lv_screen_active();
  lv_obj_set_style_bg_color(scr, COL_BG, 0);
  lv_obj_set_style_text_font(scr, &font_r14, 0);
  lv_obj_set_style_text_color(scr, COL_TEXT, 0);
  build_tiles(TILE_CLOCK);   // si parte sempre dall'orologio
  if (first_boot) ui_splash_show();
}

// Cambio lingua senza riavvio: chiude finestre e pagine aperte, ricrea le schermate con le
// scritte nuove e torna sulla stessa schermata. I dati (grammi, archivio) non vengono toccati.
void ui_rebuild() {
  int tile = s_tv ? ui_active_tile() : TILE_CLOCK;
  dlg_dismiss();
  ui_settings_close_pages();
  ui_print_end_close();
  if (s_tv) lv_obj_delete(s_tv);
  s_tv = nullptr;
  build_tiles(tile);
  ui_setup_relang();
  s_rev--;   // al prossimo giro ui_loop riempie tutto con i dati attuali
  s_arch_rev--;
  Serial.printf("[ui] schermate ridisegnate in %s\n", i18n_code());
}

static Model s_snap;

void ui_loop() {
  sensor_loop();
  ui_demo_loop();

  UiEvent ev;
  while (model_pop_event(ev)) {
    switch (ev.type) {
      case EV_SPOOL_INSERTED: spool_flow_enqueue(ev.slot); break;
      case EV_PRINT_STARTED:
        Serial.println("[ui] stampa partita: schermata stampa");
        lv_tileview_set_tile_by_index(s_tv, TILE_PRINT, 0, LV_ANIM_ON);
        break;
      case EV_PRINT_ENDED: {
        model_lock();
        const Model &m = model();
        int s = ui_display_slot(m);
        uint32_t rgb = (s >= 0 && m.slot[s].present) ? m.slot[s].color : 0x5DE0E6;
        float g = m.print.job_weight;
        int layers = m.print.total_layers;
        model_unlock();
        ui_print_end_show(ev.slot == 1, rgb, g, layers);
        break;
      }
      case EV_PORTAL_ON: {
        model_lock();
        bool cfg = model().configured;
        model_unlock();
        ui_setup_show(cfg);
        break;
      }
      case EV_PORTAL_OFF: ui_setup_hide(); break;
      case EV_CONFIG_SAVED: ui_setup_saved(); break;
      case EV_LANG_CHANGED: ui_rebuild(); break;
    }
  }
  spool_flow_poll();

  static uint32_t last = 0;
  if (millis() - last < 200) return;
  last = millis();
  bool changed;
  if (ui_demo_active()) {
    changed = ui_demo_model()->rev != s_rev;
    if (changed) s_snap = *ui_demo_model();
  } else {
    model_lock();
    changed = model().rev != s_rev;
    if (changed) s_snap = model();
    model_unlock();
  }
  if (changed) {
    s_rev = s_snap.rev;
    ui_clock_update(s_snap);
    ui_print_update(s_snap);
    ui_filament_update(s_snap);
    ui_settings_update(s_snap);
  }
  // La sequenza "Collegamento -> Collegato" controlla anche il tempo trascorso
  static uint32_t last_setup = 0;
  if (changed || millis() - last_setup > 1000) {
    last_setup = millis();
    ui_setup_update(s_snap);
  }
  if (archive_rev() != s_arch_rev) {
    s_arch_rev = archive_rev();
    ui_archive_update();
  }
}
