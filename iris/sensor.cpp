#include "sensor.h"
#include "board_pins.h"
#include "config.h"
#include "model.h"
#include <Wire.h>

static TwoWire *bus = &Wire;
static bool s_aht = false;
static uint8_t s_bmp_addr = 0;
static uint32_t s_next = 0;
static bool s_measuring = false;
static int s_fail = 0, s_aht_fail = 0;
static uint32_t s_last_detect = 0;

// CRC-8 dell'AHT20 (polinomio 0x31, valore iniziale 0xFF)
static uint8_t aht_crc(const uint8_t *d, int n) {
  uint8_t c = 0xFF;
  for (int i = 0; i < n; i++) {
    c ^= d[i];
    for (int b = 0; b < 8; b++) c = (c & 0x80) ? (c << 1) ^ 0x31 : c << 1;
  }
  return c;
}

// --- BMP280: coefficienti di calibrazione
static uint16_t dig_T1, dig_P1;
static int16_t dig_T2, dig_T3, dig_P2, dig_P3, dig_P4, dig_P5, dig_P6, dig_P7, dig_P8, dig_P9;

static bool probe(uint8_t addr) {
  bus->beginTransmission(addr);
  return bus->endTransmission() == 0;
}

static bool read_regs(uint8_t addr, uint8_t reg, uint8_t *buf, size_t n) {
  bus->beginTransmission(addr);
  bus->write(reg);
  if (bus->endTransmission(false) != 0) return false;
  if (bus->requestFrom(addr, (uint8_t)n) != n) return false;
  for (size_t i = 0; i < n; i++) buf[i] = bus->read();
  return true;
}

static void write_reg(uint8_t addr, uint8_t reg, uint8_t v) {
  bus->beginTransmission(addr);
  bus->write(reg);
  bus->write(v);
  bus->endTransmission();
}

static bool bmp_init(uint8_t addr) {
  uint8_t id;
  if (!read_regs(addr, 0xD0, &id, 1) || (id != 0x58 && id != 0x60)) return false;  // 0x60 = BME280
  uint8_t c[24];
  if (!read_regs(addr, 0x88, c, 24)) return false;
  dig_T1 = c[0] | c[1] << 8; dig_T2 = c[2] | c[3] << 8; dig_T3 = c[4] | c[5] << 8;
  dig_P1 = c[6] | c[7] << 8; dig_P2 = c[8] | c[9] << 8; dig_P3 = c[10] | c[11] << 8;
  dig_P4 = c[12] | c[13] << 8; dig_P5 = c[14] | c[15] << 8; dig_P6 = c[16] | c[17] << 8;
  dig_P7 = c[18] | c[19] << 8; dig_P8 = c[20] | c[21] << 8; dig_P9 = c[22] | c[23] << 8;
  write_reg(addr, 0xF5, 0xA0);  // standby 1 s, nessun filtro
  write_reg(addr, 0xF4, 0x27);  // oversampling x1, modalità normale
  return true;
}

// Formule di compensazione dal datasheet Bosch
static bool bmp_read(float &temp, float &press) {
  uint8_t d[6];
  if (!read_regs(s_bmp_addr, 0xF7, d, 6)) return false;
  int32_t adc_p = (int32_t)d[0] << 12 | d[1] << 4 | d[2] >> 4;
  int32_t adc_t = (int32_t)d[3] << 12 | d[4] << 4 | d[5] >> 4;
  int32_t v1 = ((((adc_t >> 3) - ((int32_t)dig_T1 << 1))) * dig_T2) >> 11;
  int32_t v2 = (((((adc_t >> 4) - (int32_t)dig_T1) * ((adc_t >> 4) - (int32_t)dig_T1)) >> 12) * dig_T3) >> 14;
  int32_t t_fine = v1 + v2;
  temp = ((t_fine * 5 + 128) >> 8) / 100.0f;
  int64_t p1 = (int64_t)t_fine - 128000;
  int64_t p2 = p1 * p1 * dig_P6;
  p2 += (p1 * dig_P5) << 17;
  p2 += (int64_t)dig_P4 << 35;
  p1 = ((p1 * p1 * dig_P3) >> 8) + ((p1 * dig_P2) << 12);
  p1 = (((int64_t)1 << 47) + p1) * dig_P1 >> 33;
  if (p1 == 0) return false;
  int64_t p = 1048576 - adc_p;
  p = (((p << 31) - p2) * 3125) / p1;
  p1 = ((int64_t)dig_P9 * (p >> 13) * (p >> 13)) >> 25;
  p2 = ((int64_t)dig_P8 * p) >> 19;
  p = ((p + p1 + p2) >> 8) + ((int64_t)dig_P7 << 4);
  press = p / 25600.0f;  // hPa
  return true;
}

static void detect() {
  s_last_detect = millis();
  s_aht = probe(0x38);
  if (s_aht) {
    uint8_t st = 0;
    read_regs(0x38, 0x71, &st, 1);
    if (!(st & 0x08)) {  // non calibrato: inizializza
      bus->beginTransmission(0x38);
      bus->write(0xBE); bus->write(0x08); bus->write(0x00);
      bus->endTransmission();
      delay(10);
    }
  }
  s_bmp_addr = 0;
  for (uint8_t a : {0x77, 0x76})
    if (probe(a) && bmp_init(a)) { s_bmp_addr = a; break; }
  if (s_aht || s_bmp_addr)
    Serial.printf("[sensore] AHT20 %s, BMP280 %s\n", s_aht ? "ok" : "assente", s_bmp_addr ? "ok" : "assente");
}

static void publish(float t, float h, float p, bool ok) {
  model_lock();
  Model &m = model();
  m.temp = t;
  m.hum = h;
  m.pressure = p;
  m.sensor_ok = ok;
  model_touch();
  model_unlock();
}

void sensor_init() {
  if (CFG_SENSOR_SDA != TP_SDA || CFG_SENSOR_SCL != TP_SCL) {
    // Linee a riposo: con le resistenze di pull-up del modulo devono essere alte (1)
    pinMode(CFG_SENSOR_SDA, INPUT);
    pinMode(CFG_SENSOR_SCL, INPUT);
    delay(2);
    Serial.printf("[sensore] a riposo SDA=%d SCL=%d (1 = ok)\n", digitalRead(CFG_SENSOR_SDA), digitalRead(CFG_SENSOR_SCL));
    pinMode(CFG_SENSOR_SDA, INPUT_PULLUP);
    pinMode(CFG_SENSOR_SCL, INPUT_PULLUP);
    delay(2);
    Serial.printf("[sensore] con pull-up interno SDA=%d SCL=%d (0 = filo verso massa)\n", digitalRead(CFG_SENSOR_SDA),
                  digitalRead(CFG_SENSOR_SCL));
    bus = &Wire1;
    // Prova i pin come configurati, poi scambiati (errore di collegamento frequente)
    const int pins[2][2] = {{CFG_SENSOR_SDA, CFG_SENSOR_SCL}, {CFG_SENSOR_SCL, CFG_SENSOR_SDA}};
    bool any = false;
    for (int k = 0; k < 2 && !any; k++) {
      Wire1.end();
      Wire1.begin(pins[k][0], pins[k][1], 100000);
      // AHT20 o BMP280, con risposta stabile (3 volte su 3): un bus disturbato risponde a caso
      int hits = 0;
      for (int r = 0; r < 3; r++) hits += (probe(0x38) || probe(0x76) || probe(0x77)) ? 1 : 0;
      bool real = hits == 3;
      String found;
      for (uint8_t a = 1; a < 127; a++)
        if (probe(a)) found += String(" 0x") + String(a, HEX);
      Serial.printf("[sensore] bus I2C SDA=%d SCL=%d, dispositivi:%s\n", pins[k][0], pins[k][1],
                    found.length() ? found.c_str() : " nessuno");
      if (real) {
        any = true;
        if (k == 1) Serial.println("[sensore] ATTENZIONE: SDA e SCL sono scambiati, li uso al contrario");
      }
    }
    if (!any) {   // niente: resta sui pin configurati (riprova ogni 10 s)
      Wire1.end();
      Wire1.begin(CFG_SENSOR_SDA, CFG_SENSOR_SCL, 100000);
    }
  }  // altrimenti Wire è già inizializzato dal touch
  detect();
  s_next = millis() + 500;
}

void sensor_loop() {
  if (millis() < s_next) return;
  if (!s_aht && !s_bmp_addr) {
    detect();             // magari è stato collegato ora
    s_next = millis() + 10000;
    if (!s_aht && !s_bmp_addr) publish(NAN, NAN, NAN, false);
    return;
  }
  if ((!s_aht || !s_bmp_addr) && millis() - s_last_detect > 10000) {
    bool had_aht = s_aht;
    uint8_t had_bmp = s_bmp_addr;
    detect();   // un sensore manca: magari ora risponde (l'altro resta com'era)
    if (had_aht) s_aht = true;
    if (had_bmp) s_bmp_addr = had_bmp;
  }
  if (s_aht && !s_measuring) {
    bus->beginTransmission(0x38);
    bus->write(0xAC); bus->write(0x33); bus->write(0x00);
    if (bus->endTransmission() == 0) {
      s_measuring = true;
      s_next = millis() + 90;   // la misura dura ~80 ms
      return;
    }
  }
  float t = NAN, h = NAN, p = NAN, bt = NAN;
  bool ok = false;
  if (s_aht && s_measuring) {
    s_measuring = false;
    uint8_t d[7];
    int got = bus->requestFrom((uint8_t)0x38, (uint8_t)7);
    if (got == 7) {
      for (int i = 0; i < 7; i++) d[i] = bus->read();
      if (!(d[0] & 0x80) && aht_crc(d, 6) == d[6]) {
        uint32_t rh = ((uint32_t)d[1] << 12) | ((uint32_t)d[2] << 4) | (d[3] >> 4);
        uint32_t rt = (((uint32_t)d[3] & 0x0F) << 16) | ((uint32_t)d[4] << 8) | d[5];
        h = rh * 100.0f / 1048576.0f;
        t = rt * 200.0f / 1048576.0f - 50.0f;
        ok = true;
        s_aht_fail = 0;
      }
    }
    if (isnan(h) && ++s_aht_fail >= 3) {
      s_aht = false;   // lo ricerca tra 10 s
      s_aht_fail = 0;
      Serial.println("[sensore] AHT20 non risponde, lo ricerco");
    }
  }
  if (s_bmp_addr && bmp_read(bt, p)) {
    if (isnan(t)) t = bt;   // senza AHT20 usa la temperatura del BMP280
    ok = true;
  }
  if (ok) {
    s_fail = 0;
    publish(t + CFG_SENSOR_TEMP_OFFSET, h, p, true);
  } else if (++s_fail >= 3) {
    s_aht = false;
    s_bmp_addr = 0;
    publish(NAN, NAN, NAN, false);
    Serial.println("[sensore] non risponde più");
  }
  s_next = millis() + 5000;
}
