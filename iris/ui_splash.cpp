// Animazione di benvenuto (primo avvio): un occhio che si apre + "Benvenuto in Iris".
// Sta su lv_layer_sys(), sopra a tutto (anche al QR del portale), e poi svanisce.
#include "ui_internal.h"

#define EYE_W 176
#define EYE_H 92

static lv_obj_t *s_splash, *s_eye, *s_pupil, *s_text;

// Tre funzioni identiche ma distinte: LVGL cancella un'animazione se ne parte un'altra
// con lo stesso oggetto e la stessa funzione, e qui le fasi dell'occhio sono in sequenza.
// (s_phase le rende diverse, così il compilatore non le fonde in una sola)
static volatile int s_phase = 0;
static void eye_open_cb(void *o, int32_t v) { s_phase = 1; lv_obj_set_height((lv_obj_t *)o, v); }
static void eye_blink_cb(void *o, int32_t v) { s_phase = 2; lv_obj_set_height((lv_obj_t *)o, v); }
static void eye_reopen_cb(void *o, int32_t v) { s_phase = 3; lv_obj_set_height((lv_obj_t *)o, v); }
static void size_cb(void *o, int32_t v) { lv_obj_set_size((lv_obj_t *)o, v, v); }
static void opa_cb(void *o, int32_t v) { lv_obj_set_style_opa((lv_obj_t *)o, v, 0); }

static void anim(lv_obj_t *o, lv_anim_exec_xcb_t cb, int32_t from, int32_t to, uint32_t dur, uint32_t delay,
                 lv_anim_path_cb_t path = lv_anim_path_ease_out) {
  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, o);
  lv_anim_set_exec_cb(&a, cb);
  lv_anim_set_values(&a, from, to);
  lv_anim_set_duration(&a, dur);
  lv_anim_set_delay(&a, delay);
  lv_anim_set_path_cb(&a, path);
  lv_anim_set_early_apply(&a, false);   // non applicare il valore iniziale prima del ritardo
  lv_anim_start(&a);
}

static void done_cb(lv_timer_t *t) {
  lv_timer_delete(t);
  anim(s_splash, opa_cb, LV_OPA_COVER, LV_OPA_TRANSP, 450, 0, lv_anim_path_linear);
  lv_obj_delete_delayed(s_splash, 500);
}

static lv_obj_t *disc(lv_obj_t *parent, int d) {
  lv_obj_t *c = lv_obj_create(parent);
  lv_obj_remove_style_all(c);
  lv_obj_set_size(c, d, d);
  lv_obj_set_style_radius(c, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_opa(c, LV_OPA_COVER, 0);
  lv_obj_remove_flag(c, LV_OBJ_FLAG_CLICKABLE);
  return c;
}

void ui_splash_show() {
  s_splash = lv_obj_create(lv_layer_sys());
  lv_obj_remove_style_all(s_splash);
  lv_obj_set_size(s_splash, 240, 240);
  lv_obj_set_style_bg_color(s_splash, lv_color_black(), 0);
  lv_obj_set_style_bg_opa(s_splash, LV_OPA_COVER, 0);
  lv_obj_add_flag(s_splash, LV_OBJ_FLAG_CLICKABLE);

  // L'occhio: un'apertura che si allarga in altezza e ritaglia l'iride
  s_eye = lv_obj_create(s_splash);
  lv_obj_remove_style_all(s_eye);
  lv_obj_set_size(s_eye, EYE_W, 2);
  lv_obj_align(s_eye, LV_ALIGN_CENTER, 0, -18);
  lv_obj_set_style_radius(s_eye, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_clip_corner(s_eye, true, 0);
  lv_obj_set_style_bg_opa(s_eye, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(s_eye, lv_color_hex(0xEDEFF2), 0);
  lv_obj_set_style_border_width(s_eye, 3, 0);
  lv_obj_set_style_border_color(s_eye, COL_ACCENT, 0);
  lv_obj_set_style_shadow_width(s_eye, 24, 0);
  lv_obj_set_style_shadow_color(s_eye, COL_ACCENT, 0);
  lv_obj_set_style_shadow_opa(s_eye, LV_OPA_50, 0);
  lv_obj_remove_flag(s_eye, LV_OBJ_FLAG_SCROLLABLE);

  // Iride con sfumatura verde, pupilla e riflesso
  lv_obj_t *iris = disc(s_eye, 76);
  lv_obj_set_style_bg_color(iris, lv_color_hex(0x3DFF8A), 0);
  lv_obj_set_style_bg_grad_color(iris, lv_color_hex(0x00602A), 0);
  lv_obj_set_style_bg_grad_dir(iris, LV_GRAD_DIR_VER, 0);
  lv_obj_set_style_border_width(iris, 3, 0);
  lv_obj_set_style_border_color(iris, lv_color_hex(0x003D1A), 0);
  lv_obj_center(iris);
  s_pupil = disc(iris, 36);
  lv_obj_set_style_bg_color(s_pupil, lv_color_black(), 0);
  lv_obj_center(s_pupil);
  lv_obj_t *glint = disc(iris, 12);
  lv_obj_set_style_bg_color(glint, lv_color_white(), 0);
  lv_obj_align(glint, LV_ALIGN_CENTER, -13, -13);

  s_text = ui_label(s_splash, &font_b18, COL_TEXT, "Benvenuto in Iris");
  lv_obj_align(s_text, LV_ALIGN_CENTER, 0, 54);
  lv_obj_set_style_opa(s_text, LV_OPA_TRANSP, 0);

  // Sequenza: si apre, si richiude un attimo (battito), si riapre, la pupilla si stringe, appare la scritta
  anim(s_eye, eye_open_cb, 2, EYE_H, 900, 300);
  anim(s_eye, eye_blink_cb, EYE_H, 6, 140, 1350, lv_anim_path_ease_in);
  anim(s_eye, eye_reopen_cb, 6, EYE_H, 220, 1490);
  anim(s_pupil, size_cb, 36, 24, 500, 1800);
  anim(s_text, opa_cb, LV_OPA_TRANSP, LV_OPA_COVER, 700, 1900);
  lv_timer_create(done_cb, 4200, nullptr);
}
