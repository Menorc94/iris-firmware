// Finestre di dialogo nello stile delle anteprime (iris_7_e_questa) e flusso "bobina inserita".
#include "ui_internal.h"
#include "archive.h"

// ================================================================== base
static lv_obj_t *s_dlg = nullptr;
static dlg_cb_t s_cb = nullptr;
static void *s_user = nullptr;

bool dlg_open() { return s_dlg != nullptr; }

// Chiude la finestra aperta come se fosse stata annullata
void dlg_dismiss() {
  if (!s_dlg) return;
  lv_obj_delete(s_dlg);
  s_dlg = nullptr;
  dlg_cb_t cb = s_cb;
  s_cb = nullptr;
  if (cb) cb(-1, s_user);
}

static lv_obj_t *dlg_base(dlg_cb_t cb, void *user) {
  s_cb = cb;
  s_user = user;
  s_dlg = lv_obj_create(lv_layer_top());
  lv_obj_remove_style_all(s_dlg);
  lv_obj_set_size(s_dlg, 240, 240);
  lv_obj_set_style_bg_color(s_dlg, COL_BG, 0);
  lv_obj_set_style_bg_opa(s_dlg, LV_OPA_COVER, 0);
  lv_obj_add_flag(s_dlg, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(s_dlg, LV_OBJ_FLAG_SCROLLABLE);
  return s_dlg;
}

static void dlg_close(int result) {
  if (!s_dlg) return;
  lv_obj_t *d = s_dlg;
  s_dlg = nullptr;
  lv_obj_delete_async(d);   // siamo dentro un evento di un suo figlio
  dlg_cb_t cb = s_cb;
  s_cb = nullptr;
  if (cb) cb(result, s_user);
}

static void result_btn_cb(lv_event_t *e) { dlg_close((int)(intptr_t)lv_event_get_user_data(e)); }

static lv_obj_t *wrap_text(lv_obj_t *p, const lv_font_t *f, lv_color_t c, const char *t, int y, int w) {
  lv_obj_t *l = ui_label(p, f, c, t);
  lv_obj_set_width(l, w);
  lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_WRAP);
  lv_obj_align(l, LV_ALIGN_TOP_MID, 0, y);
  return l;
}

// Coppia di pulsanti in basso: pieno a sinistra, contornato a destra (come nelle anteprime)
#define BTN_Y 178   // angoli dei pulsanti ad almeno 10 px dal bordo del cerchio
#define BTN_H 29
static lv_obj_t *btn_main(lv_obj_t *d, const char *t, lv_color_t bg, int x, int w) {
  lv_obj_t *b = ui_button(d, t, bg, w, BTN_H);
  lv_obj_set_pos(b, x, BTN_Y);
  return b;
}
static lv_obj_t *btn_alt(lv_obj_t *d, const char *t, int x, int w) {
  lv_obj_t *b = ui_button_outline(d, t, lv_color_hex(0x9A9CA3), lv_color_hex(0xE6E6E8), w, BTN_H);
  lv_obj_set_pos(b, x, BTN_Y);
  return b;
}

// ================================================================== conferma semplice
void dlg_confirm(const char *title, const char *text, const char *yes, const char *no, dlg_cb_t cb, void *user,
                 bool danger) {
  if (s_dlg) return;
  lv_obj_t *d = dlg_base(cb, user);
  wrap_text(d, &font_b18, COL_TEXT, title, 52, 180);
  wrap_text(d, &font_r14, COL_SOFT, text, 104, 186);
  lv_color_t c = danger ? COL_RED : COL_GREEN;
  if (no) {
    lv_obj_add_event_cb(btn_main(d, yes, c, 50, 64), result_btn_cb, LV_EVENT_CLICKED, (void *)1);
    lv_obj_add_event_cb(btn_alt(d, no, 124, 66), result_btn_cb, LV_EVENT_CLICKED, (void *)0);
  } else {
    lv_obj_add_event_cb(btn_main(d, yes, c, 80, 80), result_btn_cb, LV_EVENT_CLICKED, (void *)1);
  }
}

// ================================================================== icona bobina + titolo
static lv_obj_t *spool_header(lv_obj_t *d, uint32_t color, bool faded, const char *title) {
  lv_obj_t *ring = ui_box(d, 76, 76, COL_BG, LV_OPA_TRANSP, LV_RADIUS_CIRCLE);
  lv_obj_set_style_border_width(ring, 4, 0);
  lv_obj_set_style_border_color(ring, COL_LINE, 0);
  lv_obj_align(ring, LV_ALIGN_TOP_MID, 0, 24);
  lv_obj_t *sp = ui_spool_draw(d, 56);
  lv_obj_align(sp, LV_ALIGN_TOP_MID, 0, 34);
  ui_spool_draw_set(sp, color, 12, 12, 27, faded, false);
  lv_obj_t *t = ui_label(d, &font_b26, COL_TEXT, title);
  lv_obj_align(t, LV_ALIGN_TOP_MID, 0, 103);
  return t;
}

void dlg_spool_confirm(const char *title, uint32_t color, const char *text, const char *yes, const char *no,
                       dlg_cb_t cb, void *user) {
  if (s_dlg) return;
  lv_obj_t *d = dlg_base(cb, user);
  spool_header(d, color, false, title);
  lv_obj_t *p = ui_pill(d, 144, 24, lv_color_black(), LV_OPA_COVER, 10);
  ui_pill_text(p, &font_b15, COL_TEXT, text, 150);
  lv_obj_add_event_cb(btn_main(d, yes, COL_GREEN, 50, 64), result_btn_cb, LV_EVENT_CLICKED, (void *)1);
  lv_obj_add_event_cb(btn_alt(d, no, 124, 66), result_btn_cb, LV_EVENT_CLICKED, (void *)0);
}

// ================================================================== grammi con −/+ e capacità
// Grammi rimasti (pastiglia con −/+) e capacità nominale della bobina (pastiglia da toccare:
// 250 → 500 → 750 → 1000 → 2000 → 3000 g). L'icona mostra il riempimento grammi/capacità.
static int s_value = 0, s_cap = CFG_DEFAULT_SPOOL_G;
static lv_obj_t *s_value_lbl = nullptr, *s_cap_lbl = nullptr, *s_icon = nullptr;
static uint32_t s_icon_color = 0;
static char s_type[16];

int dlg_grams_capacity() { return s_cap; }

static void show_value() {
  char g[16];
  ui_format_grams(g, sizeof(g), s_value);
  lv_label_set_text(s_value_lbl, g);
  ui_format_grams(g, sizeof(g), s_cap);
  if (s_type[0]) lv_label_set_text_fmt(s_cap_lbl, T(S_TYPE_SPOOL_OF_FMT), s_type, g);
  else lv_label_set_text_fmt(s_cap_lbl, T(S_SPOOL_OF_FMT), g);
  float r = s_cap > 0 ? constrain((float)s_value / s_cap, 0.0f, 1.0f) : 0;
  ui_spool_draw_set(s_icon, s_icon_color, 9, 10, 10 + (int)lroundf(11 * r), false, false);
}

static void step_cb(lv_event_t *e) {
  int step = (int)(intptr_t)lv_event_get_user_data(e);
  if (lv_event_get_code(e) == LV_EVENT_LONG_PRESSED_REPEAT) step *= 5;   // tenendo premuto va più veloce
  s_value = constrain(s_value + step, 0, 5000);
  show_value();
}

static void cap_cb(lv_event_t *) {
  static const int caps[] = CFG_CAPACITIES;
  const int n = sizeof(caps) / sizeof(caps[0]);
  int i = 0;
  while (i < n && caps[i] <= s_cap) i++;
  int next = caps[i % n];
  if (s_value == s_cap || s_value > next) s_value = next;   // bobina piena: i grammi seguono la capacità
  s_cap = next;
  show_value();
}

static void ok_cb(lv_event_t *) { dlg_close(s_value); }

static lv_obj_t *round_btn(lv_obj_t *d, UiIcon icon, int x, int step) {
  lv_obj_t *b = lv_button_create(d);
  lv_obj_set_size(b, 28, 28);
  lv_obj_set_pos(b, x, 146);
  lv_obj_set_style_radius(b, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_color(b, COL_CARD, 0);
  lv_obj_set_style_bg_color(b, COL_LINE, LV_STATE_PRESSED);
  lv_obj_set_style_shadow_width(b, 0, 0);
  lv_obj_set_style_pad_all(b, 0, 0);
  lv_obj_set_ext_click_area(b, 6);
  lv_obj_center(ui_icon(b, icon, COL_TEXT, 16, 16));
  lv_obj_add_event_cb(b, step_cb, LV_EVENT_SHORT_CLICKED, (void *)(intptr_t)step);
  lv_obj_add_event_cb(b, step_cb, LV_EVENT_LONG_PRESSED_REPEAT, (void *)(intptr_t)step);
  return b;
}

void dlg_grams(const char *title, uint32_t color, const char *type, int value, int capacity, const char *ok,
               dlg_cb_t cb, void *user) {
  if (s_dlg) return;
  lv_obj_t *d = dlg_base(cb, user);
  s_value = value;
  s_cap = capacity > 0 ? capacity : CFG_DEFAULT_SPOOL_G;
  s_icon_color = color;
  strlcpy(s_type, type ? type : "", sizeof(s_type));

  // Icona bobina più piccola, per fare posto alla capacità
  lv_obj_t *ring = ui_box(d, 58, 58, COL_BG, LV_OPA_TRANSP, LV_RADIUS_CIRCLE);
  lv_obj_set_style_border_width(ring, 4, 0);
  lv_obj_set_style_border_color(ring, COL_LINE, 0);
  lv_obj_align(ring, LV_ALIGN_TOP_MID, 0, 20);
  s_icon = ui_spool_draw(d, 44);
  lv_obj_align(s_icon, LV_ALIGN_TOP_MID, 0, 27);

  lv_obj_t *cp = ui_pill(d, 82, 23, COL_CARD, LV_OPA_COVER, 12);
  lv_obj_add_flag(cp, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_ext_click_area(cp, 6);
  lv_obj_set_style_bg_color(cp, COL_LINE, LV_STATE_PRESSED);
  lv_obj_add_event_cb(cp, cap_cb, LV_EVENT_CLICKED, nullptr);
  s_cap_lbl = ui_pill_text(cp, &font_r14, COL_SOFT, "", 160);

  lv_obj_t *t = ui_label(d, &font_b26, COL_TEXT, title);
  lv_obj_align(t, LV_ALIGN_TOP_MID, 0, 106);

  // Solo il peso, più grande, tra − e +
  lv_obj_t *p = ui_pill(d, 146, 28, lv_color_black(), LV_OPA_COVER, 12);
  s_value_lbl = ui_label(p, &font_b18, COL_TEXT, "");
  show_value();
  round_btn(d, ICON_MINUS, 46, -10);
  round_btn(d, ICON_PLUS, 166, 10);

  lv_obj_add_event_cb(btn_main(d, ok, COL_GREEN, 50, 64), ok_cb, LV_EVENT_CLICKED, nullptr);
  lv_obj_add_event_cb(btn_alt(d, T(S_CANCEL), 124, 66), result_btn_cb, LV_EVENT_CLICKED, (void *)-1);
}
// ================================================================== elenco
static void list_item_cb(lv_event_t *e) { dlg_close((int)(intptr_t)lv_event_get_user_data(e)); }

void dlg_list(const char *title, const char *const *names, const char *const *rights, const uint32_t *colors, int n,
              dlg_cb_t cb, void *user) {
  if (s_dlg) return;
  lv_obj_t *d = dlg_base(cb, user);
  lv_obj_t *t = ui_label(d, &font_b18, COL_TEXT, title);
  lv_obj_align(t, LV_ALIGN_TOP_MID, 0, 28);   // titolo lungo: più in basso, dove il cerchio è largo
  lv_obj_t *list = lv_obj_create(d);
  ui_clear_style(list);
  lv_obj_add_flag(list, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_size(list, 191, 110);
  lv_obj_align(list, LV_ALIGN_TOP_MID, 0, 58);
  lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(list, 13, 0);
  lv_obj_set_scroll_dir(list, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(list, LV_SCROLLBAR_MODE_OFF);
  for (int i = 0; i < n; i++) {
    bool has = colors && colors[i] != DLG_NO_COLOR;
    lv_obj_t *r = ui_archive_row(list, has ? colors[i] : 0, has, names[i], rights ? rights[i] : nullptr);
    lv_obj_add_event_cb(r, list_item_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);
  }
  lv_obj_t *b = btn_alt(d, T(S_CANCEL), 82, 76);
  lv_obj_add_event_cb(b, result_btn_cb, LV_EVENT_CLICKED, (void *)-1);
}

// ================================================================== flusso bobina
static int s_queue[8];
static int s_qn = 0;
static bool s_busy = false;
static int s_slot = -1;
static Slot s_cur;
static ArchEntry s_matches[6];
static int s_nmatch = 0;

void spool_flow_enqueue(int slot) {
  for (int i = 0; i < s_qn; i++) if (s_queue[i] == slot) return;
  if (s_qn < 8) s_queue[s_qn++] = slot;
}

static void finish() {
  s_busy = false;
  s_slot = -1;
}

// Grammi rimasti + capacità nominale scelta nella finestra
static void weight_cb(int v, void *) {
  if (v >= 0) {
    Serial.printf("[bobina] %s: %d g su %d g\n", ui_slot_name(s_slot), v, dlg_grams_capacity());
    model_set_spool(s_slot, v, dlg_grams_capacity());
  }
  finish();
}

static void ask_new_weight() {
  dlg_grams(T(S_NEW_SPOOL_Q), s_cur.color, s_cur.type, CFG_DEFAULT_SPOOL_G, CFG_DEFAULT_SPOOL_G, T(S_YES), weight_cb,
            nullptr);
}

static void use_match(int i) {
  model_set_spool(s_slot, s_matches[i].grams, s_matches[i].initial);
  archive_remove(s_matches[i]);
  finish();
}

static void match_cb(int r, void *) {
  if (r == 1) use_match(0);
  else ask_new_weight();   // "Nuova"
}

static void list_cb(int r, void *) {
  if (r < 0) finish();
  else if (r < s_nmatch) use_match(r);
  else ask_new_weight();
}

static void match_name(char *buf, size_t n, const ArchEntry &e) {
  char name[24];
  strlcpy(name, color_name(e.color), sizeof(name));
  snprintf(buf, n, "%s %s", e.type, name);
}

static void start(int slot) {
  model_lock();
  Slot s = model().slot[slot];
  model_unlock();
  if (!s.present || s.known) return;

  s_busy = true;
  s_slot = slot;
  s_cur = s;
  s_nmatch = archive_find(s.type, s.color, s_matches, 6);
  Serial.printf("[bobina] chiedo per %s: %s #%06lX, %d uguali in archivio\n", ui_slot_name(slot), s.type,
                (unsigned long)s.color, s_nmatch);

  if (s_nmatch == 1) {
    char m[40], g[16], txt[64];
    match_name(m, sizeof(m), s_matches[0]);
    ui_format_grams(g, sizeof(g), s_matches[0].grams);
    snprintf(txt, sizeof(txt), "%s · %s", m, g);
    dlg_spool_confirm(T(S_IS_THIS_Q), s_matches[0].color, txt, T(S_YES), T(S_NEW), match_cb, nullptr);
  } else if (s_nmatch > 1) {
    static char names[7][40], rights[7][16];
    static const char *pn[7], *pr[7];
    static uint32_t cols[7];
    for (int i = 0; i < s_nmatch; i++) {
      match_name(names[i], sizeof(names[i]), s_matches[i]);
      ui_format_grams(rights[i], sizeof(rights[i]), s_matches[i].grams);
      pn[i] = names[i];
      pr[i] = rights[i];
      cols[i] = s_matches[i].color;
    }
    strlcpy(names[s_nmatch], T(S_NEW_SPOOL), sizeof(names[0]));
    rights[s_nmatch][0] = 0;
    pn[s_nmatch] = names[s_nmatch];
    pr[s_nmatch] = nullptr;
    cols[s_nmatch] = DLG_NO_COLOR;
    dlg_list(T(S_WHICH_SPOOL_Q), pn, pr, cols, s_nmatch + 1, list_cb, nullptr);
  } else {
    ask_new_weight();
  }
}

void spool_flow_poll() {
  if (s_busy || dlg_open() || s_qn == 0) return;
  int slot = s_queue[0];
  memmove(s_queue, s_queue + 1, sizeof(int) * (s_qn - 1));
  s_qn--;
  start(slot);
}

// ------------------------------------------------------------------ correzione manuale
static int s_corr_slot = -1;
static void correct_cb(int v, void *) {
  if (v >= 0 && s_corr_slot >= 0) model_set_spool(s_corr_slot, v, dlg_grams_capacity());
  s_corr_slot = -1;
}

void spool_flow_correct(int slot) {
  if (dlg_open() || s_busy) return;
  model_lock();
  Slot s = model().slot[slot];
  model_unlock();
  if (!s.present) return;
  s_corr_slot = slot;
  int cap = s.known && s.initial > 0 ? (int)lroundf(s.initial) : CFG_DEFAULT_SPOOL_G;
  dlg_grams(T(S_CORRECT), s.color, s.type, s.known ? (int)lroundf(s.grams) : cap, cap, T(S_OK), correct_cb, nullptr);
}
