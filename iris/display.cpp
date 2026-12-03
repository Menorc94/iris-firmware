#include <esp_task_wdt.h>
#include "display.h"
#include "board_pins.h"
#include <Arduino.h>
#include <Wire.h>
#include "lcd_gc9a01.h"

// ---------------------------------------------------------------- LCD
static uint8_t s_brightness = 200;

// Buffer di disegno LVGL: 1/6 di schermo, doppio, in RAM interna (DMA)
#define BUF_LINES 40
static uint16_t *buf1, *buf2;

static uint16_t *s_shot = nullptr;   // cattura dello schermo in corso (PSRAM)

static void flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map) {
  uint32_t count = lv_area_get_width(area) * lv_area_get_height(area);
  if (s_shot) {
    int w = lv_area_get_width(area);
    for (int y = area->y1; y <= area->y2; y++)
      memcpy(s_shot + y * LCD_W + area->x1, (uint16_t *)px_map + (y - area->y1) * w, w * 2);
  }
  lv_draw_sw_rgb565_swap(px_map, count);  // LVGL è little-endian, il pannello vuole big-endian
  lcd_push(area->x1, area->y1, area->x2, area->y2, (uint16_t *)px_map, count);
  lv_display_flush_ready(disp);
}

// ---------------------------------------------------------------- Touch CST816S
static bool cst_read(uint8_t reg, uint8_t *data, size_t len) {
  Wire.beginTransmission(TP_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((uint8_t)TP_ADDR, (uint8_t)len) != len) return false;
  for (size_t i = 0; i < len; i++) data[i] = Wire.read();
  return true;
}

static void cst_write(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(TP_ADDR);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

static void touch_init() {
  pinMode(TP_INT, INPUT_PULLUP);
  pinMode(TP_RST, OUTPUT);
  digitalWrite(TP_RST, LOW);
  delay(10);
  digitalWrite(TP_RST, HIGH);
  delay(50);
  Wire.begin(TP_SDA, TP_SCL, 400000);
  cst_write(0xFE, 0x01);  // disabilita l'auto-sleep, così il polling risponde sempre
  uint8_t id = 0;
  if (cst_read(0xA7, &id, 1)) Serial.printf("[touch] CST816 chip id 0x%02X\n", id);
  else Serial.println("[touch] CST816 non risponde");
}

static void touch_read_cb(lv_indev_t *indev, lv_indev_data_t *data) {
  uint8_t d[5];  // 0x02: n.dita, 0x03..0x06: XH XL YH YL
  if (cst_read(0x02, d, 5) && (d[0] & 0x0F) > 0) {
    data->point.x = ((d[1] & 0x0F) << 8) | d[2];
    data->point.y = ((d[3] & 0x0F) << 8) | d[4];
    data->state = LV_INDEV_STATE_PRESSED;
  } else {
    data->state = LV_INDEV_STATE_RELEASED;
  }
}

bool display_touch_pressed() {
  uint8_t n = 0;
  return cst_read(0x02, &n, 1) && (n & 0x0F) > 0;
}

// ---------------------------------------------------------------- API
static uint32_t tick_cb() { return millis(); }

void display_set_brightness(uint8_t level) {
  s_brightness = level;
  ledcWrite(LCD_BL, level);
}

uint8_t display_get_brightness() { return s_brightness; }

void display_init(uint8_t brightness) {
  lcd_init(80000000);
  lcd_fill(0x0000);

  ledcAttach(LCD_BL, 5000, 8);
  display_set_brightness(brightness);

  touch_init();

  lv_init();
  lv_tick_set_cb(tick_cb);

  size_t buf_bytes = LCD_W * BUF_LINES * sizeof(uint16_t);
  buf1 = (uint16_t *)heap_caps_malloc(buf_bytes, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
  buf2 = (uint16_t *)heap_caps_malloc(buf_bytes, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);

  lv_display_t *disp = lv_display_create(LCD_W, LCD_H);
  lv_display_set_flush_cb(disp, flush_cb);
  lv_display_set_buffers(disp, buf1, buf2, buf_bytes, LV_DISPLAY_RENDER_MODE_PARTIAL);

  lv_indev_t *indev = lv_indev_create();
  lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(indev, touch_read_cb);
}

void display_loop() {
  uint32_t wait = lv_timer_handler();
  if (wait > 5) wait = 5;
  delay(wait);
}

void display_screenshot() {
  s_shot = (uint16_t *)heap_caps_calloc(LCD_W * LCD_H, 2, MALLOC_CAP_SPIRAM);
  if (!s_shot) return;
  lv_obj_invalidate(lv_screen_active());
  lv_refr_now(nullptr);
  uint16_t *img = s_shot;
  s_shot = nullptr;
  // Formato: riga "SHOT w h", poi una riga di esadecimale RGB565 per ogni riga di pixel, poi "SHOT-END"
  Serial.printf("\nSHOT %d %d\n", LCD_W, LCD_H);
  static const char hex[] = "0123456789ABCDEF";
  char line[LCD_W * 4 + 2];
  for (int y = 0; y < LCD_H; y++) {
    for (int x = 0; x < LCD_W; x++) {
      uint16_t v = img[y * LCD_W + x];
      for (int k = 0; k < 4; k++) line[x * 4 + k] = hex[(v >> (12 - 4 * k)) & 0xF];
    }
    line[LCD_W * 4] = '\n';
    Serial.write((const uint8_t *)line, LCD_W * 4 + 1);
    esp_task_wdt_reset();   // la cattura dura ~20 s: il watchdog non deve scattare
  }
  Serial.println("SHOT-END");
  heap_caps_free(img);
}