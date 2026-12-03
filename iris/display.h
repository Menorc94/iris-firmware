#pragma once
#include <lvgl.h>

// Inizializza LCD, retroilluminazione, touch e LVGL.
void display_init(uint8_t brightness);

// Da chiamare nel loop(): esegue i timer/refresh di LVGL.
void display_loop();

// Luminosità 0..255
void display_set_brightness(uint8_t level);
uint8_t display_get_brightness();

// Sviluppo: ridisegna tutto lo schermo e lo invia sulla seriale (tools\screenshot.ps1)
void display_screenshot();
bool display_touch_pressed();   // dito sullo schermo (lettura diretta, anche prima dell'interfaccia)
