#pragma once
#include <stdint.h>

// Driver minimale GC9A01 su SPI hardware (FSPI).
// Sequenza di init ripresa da Arduino_GFX (moononournation), non compatibile
// col core esp32 4.x al momento della scrittura.
void lcd_init(uint32_t spi_hz = 80000000);

// Scrive un rettangolo di pixel RGB565 già in big-endian (ordine del pannello).
void lcd_push(int16_t x1, int16_t y1, int16_t x2, int16_t y2, const uint16_t *px, uint32_t count);

void lcd_fill(uint16_t color);
