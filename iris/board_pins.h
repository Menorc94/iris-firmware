#pragma once
// Waveshare ESP32-S3-Touch-LCD-1.28 (ESP32-S3R2, 16MB flash, 2MB PSRAM)

// LCD GC9A01 240x240 su SPI
#define LCD_DC    8
#define LCD_CS    9
#define LCD_SCLK  10
#define LCD_MOSI  11
#define LCD_MISO  12
#define LCD_RST   14
#define LCD_BL    2

#define LCD_W 240
#define LCD_H 240

// Touch CST816S su I2C (bus condiviso con l'IMU QMI8658)
#define TP_SDA    6
#define TP_SCL    7
#define TP_INT    5
#define TP_RST    13
#define TP_ADDR   0x15
