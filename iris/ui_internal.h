#pragma once
// Parti comuni dell'interfaccia (solo task UI / LVGL)
#include <lvgl.h>
#include "model.h"
#include "config.h"
#include "i18n.h"   // T(S_...): tutte le scritte stanno in i18n_strings.h

// Font Nunito (tools/genfonts_all.ps1). r = regular, b = extra-bold, n = solo cifre.
// I font "o" sono il contorno: stessa posizione del testo, da mettere sotto.
LV_FONT_DECLARE(font_r14);
LV_FONT_DECLARE(font_b12);
LV_FONT_DECLARE(font_b15);
LV_FONT_DECLARE(font_b18);
LV_FONT_DECLARE(font_b26);
LV_FONT_DECLARE(font_b30);
LV_FONT_DECLARE(font_b30o);
LV_FONT_DECLARE(font_n32);
LV_FONT_DECLARE(font_n54);
LV_FONT_DECLARE(font_n64);
LV_FONT_DECLARE(font_n64o);

// Palette delle anteprime
#define COL_BG      lv_color_hex(0x15171D)   // sfondo
#define COL_PILL    lv_color_hex(0x0C0D10)   // pastiglie scure
#define COL_CARD    lv_color_hex(0x1F222A)   // righe archivio, riquadri impostazioni, mozzo bobina
#define COL_TRACK   lv_color_hex(0x2A2D36)   // binario anello bobina / colonne AMS
#define COL_TRACK2  lv_color_hex(0x1F2A33)   // binario anello secondi
#define COL_LINE    lv_color_hex(0x3A3D46)   // cerchi e bordi
#define COL_TEXT    lv_color_hex(0xFFFFFF)
#define COL_SOFT    lv_color_hex(0xC9CACD)   // testo secondario chiaro (data)
#define COL_DIM     lv_color_hex(0x8E9099)   // testo secondario
#define COL_CYAN    lv_color_hex(0x5DE0E6)
#define COL_ORANGE  lv_color_hex(0xFAC775)
#define COL_BLUE    lv_color_hex(0x85B7EB)
#define COL_BUTTON  lv_color_hex(0x378ADD)   // pulsante "Configura"
#define COL_GREEN   lv_color_hex(0x1D9E75)   // spunta, pulsante "Sì"
#define COL_OK      lv_color_hex(0x5DCAA5)   // pallino di stato verde
#define COL_RED     lv_color_hex(0xE24B4A)
#define COL_PINK    lv_color_hex(0xF09595)   // testo "Reset"
#define COL_ACCENT  COL_CYAN
#define COL_PANEL   COL_CARD

// Icone disegnate (niente immagini)
enum UiIcon {
  ICON_THERMO, ICON_DROP, ICON_CLOCK, ICON_NOZZLE, ICON_BED, ICON_WIFI, ICON_PRINTER,
  ICON_SUN, ICON_CHECK, ICON_CROSS, ICON_ARROW_DOWN, ICON_MINUS, ICON_PLUS
};

// Aiuti
lv_obj_t *ui_label(lv_obj_t *parent, const lv_font_t *font, lv_color_t color, const char *text = "");
lv_obj_t *ui_box(lv_obj_t *parent, int w, int h, lv_color_t bg, lv_opa_t opa = LV_OPA_COVER, int radius = 0);
lv_obj_t *ui_dot(lv_obj_t *parent, int d, lv_color_t c);
lv_obj_t *ui_icon(lv_obj_t *parent, UiIcon icon, lv_color_t color, int w, int h);
void ui_icon_set(lv_obj_t *icon, UiIcon type);
// Pastiglia: riga orizzontale con angoli tondi, larga quanto il contenuto, centrata in x
lv_obj_t *ui_pill(lv_obj_t *parent, int y, int h, lv_color_t bg, lv_opa_t opa = LV_OPA_COVER, int pad = 10);
// Testo dentro una pastiglia; se supera max_w scorre
lv_obj_t *ui_pill_text(lv_obj_t *pill, const lv_font_t *font, lv_color_t color, const char *text, int max_w);
lv_obj_t *ui_button(lv_obj_t *parent, const char *text, lv_color_t bg, int w, int h);
lv_obj_t *ui_button_outline(lv_obj_t *parent, const char *text, lv_color_t border, lv_color_t text_color, int w, int h);
// Testo con contorno (font + font contorno con lo stesso Pad): restituisce il testo, il contorno lo segue
lv_obj_t *ui_outlined(lv_obj_t *parent, const lv_font_t *font, const lv_font_t *outline, lv_color_t fill,
                      lv_color_t stroke, const char *text);
void ui_outlined_set(lv_obj_t *label, const char *text);
void ui_outlined_color(lv_obj_t *label, lv_color_t stroke);

void ui_clear_style(lv_obj_t *o);      // oggetto "vuoto": niente sfondo, bordo, padding, scroll
lv_color_t ui_spool_color(uint32_t rgb);   // colore reale del filamento (il nero appena schiarito)
lv_color_t ui_shade(lv_color_t c, int pct);   // stesso colore al pct% di luminosità (scurito)
bool ui_is_light(uint32_t rgb);        // filamento chiaro: i testi sopra diventano neri
lv_color_t ui_stroke_for(uint32_t rgb);   // contorno dei numeri grandi sopra il filamento
int ui_display_slot(const Model &m);   // come model_display_slot, ma su una copia del modello
const char *ui_slot_name(int s);       // "A1".."A4" o "Esterna"
void ui_format_grams(char *buf, size_t n, float g);   // "742 g" / "12,5 kg"
void ui_capitalize(char *s);

// Schermate (create dentro le tile del tileview)
void ui_clock_create(lv_obj_t *tile);
void ui_clock_update(const Model &m);
void ui_print_create(lv_obj_t *tile);
void ui_print_update(const Model &m);
void ui_filament_create(lv_obj_t *tile);
void ui_filament_update(const Model &m);
void ui_archive_create(lv_obj_t *tile);
void ui_archive_update();
struct ArchEntry;
void ui_archive_show(const ArchEntry *items, int n);
void ui_settings_create(lv_obj_t *tile);
void ui_settings_update(const Model &m);

// Fine stampa: schermo pieno con coriandoli, 60 s poi orologio
void ui_print_end_show(bool ok, uint32_t color, float grams, int layers);
void ui_print_end_close();

// Animazione di benvenuto
void ui_splash_show();

// Overlay del portale di configurazione
void ui_setup_show(bool configured);
void ui_setup_saved();                 // dati salvati: "Collegamento..." -> "Collegato" -> orologio
void ui_setup_update(const Model &m);
void ui_setup_hide();
void ui_show_clock();
void ui_show_tile(int idx);
int ui_active_tile();
void ui_settings_show_info();
void ui_settings_show_ask();
void ui_settings_show_widget();
void ui_settings_close_pages();
void ui_settings_show_lang();
void ui_setup_relang();                // pagina dei QR ridisegnata nella nuova lingua
void ui_rebuild();                     // ridisegna tutte le schermate (cambio lingua)

// Finestre di dialogo
typedef void (*dlg_cb_t)(int result, void *user);
// no = nullptr: un solo pulsante (messaggio). danger: pulsante di conferma rosso.
void dlg_confirm(const char *title, const char *text, const char *yes, const char *no, dlg_cb_t cb, void *user,
                 bool danger = false);
// "È questa?": icona bobina, titolo, pastiglia, Sì / altro. result 1 = sì, 0 = altro
void dlg_spool_confirm(const char *title, uint32_t color, const char *text, const char *yes, const char *no,
                       dlg_cb_t cb, void *user);
lv_obj_t *ui_archive_row(lv_obj_t *parent, uint32_t rgb, bool has_color, const char *name, const char *right);
// Grammi rimasti (−/+) e capacità nominale (pastiglia da toccare). result = grammi, -1 se annullato;
// la capacità scelta si legge con dlg_grams_capacity() dentro la callback.
void dlg_grams(const char *title, uint32_t color, const char *type, int value, int capacity, const char *ok,
               dlg_cb_t cb, void *user);
int dlg_grams_capacity();
// Elenco di scelte; result = indice, -1 se annullato
// Righe nello stile dell'archivio; colors[i] = DLG_NO_COLOR mostra un "+"
#define DLG_NO_COLOR 0xFFFFFFFFu
void dlg_list(const char *title, const char *const *names, const char *const *rights, const uint32_t *colors, int n,
              dlg_cb_t cb, void *user);
bool dlg_open();
void dlg_dismiss();
// Disegno di una bobina vista dall'alto (anelli nel colore del filamento): usato da schermata e dialoghi
lv_obj_t *ui_spool_draw(lv_obj_t *parent, int size);
void ui_spool_draw_set(lv_obj_t *o, uint32_t rgb, int hub_r, int fil_min_r, int fil_r, bool faded, bool holes);

// Flusso "bobina inserita"
void spool_flow_enqueue(int slot);
void spool_flow_correct(int slot);   // correzione manuale grammi
void spool_flow_poll();              // avvia il prossimo dialogo se libero

// Strumenti di sviluppo via seriale (schermate di prova, cattura schermo)
void ui_demo_loop();
bool ui_demo_active();
const Model *ui_demo_model();
