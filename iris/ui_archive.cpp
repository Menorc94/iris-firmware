// Schermata 5: ARCHIVIO BOBINE (anteprima iris_6_archivio)
#include "ui_internal.h"
#include "archive.h"

static lv_obj_t *s_list, *s_empty, *s_footer;
static ArchEntry s_items[CFG_ARCHIVE_MAX];
static ArchEntry s_pending;

static void delete_cb(int r, void *) {
  if (r == 1) archive_remove(s_pending);
}

static void item_cb(lv_event_t *e) {
  int i = (int)(intptr_t)lv_event_get_user_data(e);
  s_pending = s_items[i];
  char g[16], txt[96];
  ui_format_grams(g, sizeof(g), s_pending.grams);
  snprintf(txt, sizeof(txt), "%s %s · %s", s_pending.type, color_name(s_pending.color), g);
  dlg_confirm("Eliminare dall'archivio?", txt, "Elimina", "No", delete_cb, nullptr, true);
}

static void clear_cb(int r, void *) {
  if (r == 1) archive_clear();
}

// Tenendo premuto il titolo si svuota tutto l'archivio
static void clear_click_cb(lv_event_t *) {
  if (archive_count() == 0) return;
  dlg_confirm("Svuotare l'archivio?", "Tutte le bobine salvate verranno eliminate.", "Svuota", "No", clear_cb,
              nullptr, true);
}

// Riga nello stile dell'anteprima: anello colorato, tipo e colore, grammi a destra
lv_obj_t *ui_archive_row(lv_obj_t *parent, uint32_t rgb, bool has_color, const char *name, const char *right) {
  lv_obj_t *r = ui_box(parent, 191, 28, COL_CARD, LV_OPA_COVER, 14);
  lv_obj_add_flag(r, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_bg_color(r, COL_LINE, LV_STATE_PRESSED);
  if (has_color) {
    lv_obj_t *ring = ui_box(r, 18, 18, COL_BG, LV_OPA_TRANSP, LV_RADIUS_CIRCLE);
    lv_obj_set_style_border_width(ring, 4, 0);
    lv_obj_set_style_border_color(ring, ui_spool_color(rgb), 0);
    lv_obj_align(ring, LV_ALIGN_LEFT_MID, 9, 0);
  } else {
    lv_obj_t *p = ui_icon(r, ICON_PLUS, COL_TEXT, 18, 18);
    lv_obj_align(p, LV_ALIGN_LEFT_MID, 9, 0);
  }
  // Il nome occupa lo spazio che resta a sinistra dei grammi (6 px di distacco)
  int rw = 0;
  if (right) {
    lv_point_t sz;
    lv_text_get_size(&sz, right, &font_b15, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    rw = sz.x + 6;
  }
  lv_obj_t *n = ui_label(r, &font_b15, COL_TEXT, name);
  lv_obj_set_width(n, 191 - 34 - 11 - rw);
  lv_label_set_long_mode(n, LV_LABEL_LONG_MODE_SCROLL_CIRCULAR);   // una riga sola: i nomi lunghi scorrono
  lv_obj_align(n, LV_ALIGN_LEFT_MID, 34, 0);
  if (right) {
    lv_obj_t *g = ui_label(r, &font_b15, lv_color_hex(0xA9ABB2), right);
    lv_obj_align(g, LV_ALIGN_RIGHT_MID, -11, 0);
  }
  return r;
}

void ui_archive_create(lv_obj_t *tile) {
  lv_obj_t *title = ui_label(tile, &font_b18, COL_TEXT, "Archivio");
  lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 21);
  lv_obj_add_flag(title, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(title, clear_click_cb, LV_EVENT_LONG_PRESSED, nullptr);

  s_list = lv_obj_create(tile);
  ui_clear_style(s_list);
  lv_obj_add_flag(s_list, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_size(s_list, 191, 110);
  lv_obj_align(s_list, LV_ALIGN_TOP_MID, 0, 55);
  lv_obj_set_flex_flow(s_list, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(s_list, 13, 0);
  lv_obj_set_scroll_dir(s_list, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(s_list, LV_SCROLLBAR_MODE_OFF);

  s_empty = ui_label(tile, &font_b15, COL_SOFT, "Archivio vuoto");
  lv_obj_align(s_empty, LV_ALIGN_CENTER, 0, -10);

  s_footer = ui_label(tile, &font_r14, COL_DIM, "qui le bobine tolte");
  lv_obj_set_width(s_footer, 150);
  lv_obj_set_style_text_align(s_footer, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(s_footer, LV_LABEL_LONG_MODE_SCROLL_CIRCULAR);
  lv_obj_align(s_footer, LV_ALIGN_TOP_MID, 0, 176);
  ui_archive_update();
}

void ui_archive_update() {
  int n = archive_count();
  static ArchEntry items[CFG_ARCHIVE_MAX];
  for (int i = 0; i < n; i++) archive_get(n - 1 - i, items[i]);   // più recenti in alto
  ui_archive_show(items, n);
}

void ui_archive_show(const ArchEntry *items, int n) {
  lv_obj_clean(s_list);
  for (int i = 0; i < n; i++) s_items[i] = items[i];
  for (int i = 0; i < n; i++) {
    const ArchEntry &e = s_items[i];
    char name[40], g[16];
    snprintf(name, sizeof(name), "%s %s", e.type, color_name(e.color));
    ui_format_grams(g, sizeof(g), e.grams);
    lv_obj_t *row = ui_archive_row(s_list, e.color, true, name, g);
    lv_obj_add_event_cb(row, item_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);
  }
  if (n) lv_obj_add_flag(s_empty, LV_OBJ_FLAG_HIDDEN);
  else lv_obj_remove_flag(s_empty, LV_OBJ_FLAG_HIDDEN);
}
