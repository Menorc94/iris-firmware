/* Configurazione LVGL 9 per il contafilamento.
 * Le opzioni non definite qui prendono il default di lv_conf_internal.h.
 * build.ps1 copia questo file in Documents\Arduino\libraries\lv_conf.h
 * (posizione dove la libreria LVGL lo cerca con Arduino). */
#ifndef LV_CONF_H
#define LV_CONF_H

#define LV_COLOR_DEPTH 16

/* Memoria: malloc di sistema (le allocazioni grandi finiscono in PSRAM) */
#define LV_USE_STDLIB_MALLOC  LV_STDLIB_CLIB
#define LV_USE_STDLIB_STRING  LV_STDLIB_CLIB
#define LV_USE_STDLIB_SPRINTF LV_STDLIB_CLIB

/* Refresh */
#define LV_DEF_REFR_PERIOD 16
#define LV_DPI_DEF 200

#define LV_USE_OS LV_OS_NONE
#define LV_USE_LOG 0

/* Font integrati: usati per i simboli (Wi-Fi, frecce...) e come riserva.
 * I testi usano i font generati con gli accenti (font_it_*.c). */
#define LV_FONT_MONTSERRAT_14 1
#define LV_FONT_MONTSERRAT_20 1
#define LV_FONT_MONTSERRAT_48 1
#define LV_FONT_DEFAULT &lv_font_montserrat_14

/* Widget extra */
#define LV_USE_QRCODE 1

/* Niente demo/esempi */
#define LV_BUILD_EXAMPLES 0
#define LV_USE_DEMO_WIDGETS 0

#endif /* LV_CONF_H */
