#include "archive.h"
#include "config.h"
#include "model.h"
#include <Preferences.h>
#include <time.h>

static ArchEntry s_items[CFG_ARCHIVE_MAX];
static int s_count = 0;
static uint32_t s_rev = 1;
static SemaphoreHandle_t s_mx;

static void save() {
  Preferences p;
  p.begin("archive", false);
  p.putBytes("items", s_items, sizeof(ArchEntry) * s_count);
  p.putInt("count", s_count);
  p.end();
  s_rev++;
}

void archive_init() {
  s_mx = xSemaphoreCreateRecursiveMutex();
  Preferences p;
  p.begin("archive", true);
  s_count = p.getInt("count", 0);
  if (s_count < 0 || s_count > CFG_ARCHIVE_MAX) s_count = 0;
  if (s_count) p.getBytes("items", s_items, sizeof(ArchEntry) * s_count);
  bool migrate = p.getUChar("capv", 0) < 1;
  p.end();
  if (migrate) {   // 'initial' ora è la capacità nominale (prima era il peso inserito)
    for (int i = 0; i < s_count; i++) s_items[i].initial = spool_capacity_for(max(s_items[i].initial, s_items[i].grams));
    save();
    Preferences w;
    w.begin("archive", false);
    w.putUChar("capv", 1);
    w.end();
    Serial.printf("[archivio] capacità ricalcolate per %d bobine\n", s_count);
  }
  Serial.printf("[archivio] %d bobine\n", s_count);
}

static bool same(const ArchEntry &a, const ArchEntry &b) {
  return strcmp(a.type, b.type) == 0 && a.color == b.color && a.grams == b.grams && a.when == b.when;
}

void archive_add(const char *type, uint32_t color, float grams, float initial) {
  xSemaphoreTakeRecursive(s_mx, portMAX_DELAY);
  if (s_count == CFG_ARCHIVE_MAX) {  // pieno: scarta la più vecchia
    memmove(&s_items[0], &s_items[1], sizeof(ArchEntry) * (CFG_ARCHIVE_MAX - 1));
    s_count--;
  }
  ArchEntry &e = s_items[s_count++];
  memset(&e, 0, sizeof(e));
  strlcpy(e.type, type, sizeof(e.type));
  e.color = color;
  e.grams = grams;
  e.initial = initial;
  e.when = (uint32_t)time(nullptr);
  save();
  Serial.printf("[archivio] aggiunta %s #%06lX %.0f g\n", type, (unsigned long)color, grams);
  xSemaphoreGiveRecursive(s_mx);
}

int archive_count() { return s_count; }

bool archive_get(int i, ArchEntry &out) {
  xSemaphoreTakeRecursive(s_mx, portMAX_DELAY);
  bool ok = i >= 0 && i < s_count;
  if (ok) out = s_items[i];
  xSemaphoreGiveRecursive(s_mx);
  return ok;
}

int archive_find(const char *type, uint32_t color, ArchEntry *out, int n) {
  xSemaphoreTakeRecursive(s_mx, portMAX_DELAY);
  int found = 0;
  for (int i = s_count - 1; i >= 0 && found < n; i--) {  // le più recenti prima
    if (strcasecmp(s_items[i].type, type) == 0 && s_items[i].color == color) out[found++] = s_items[i];
  }
  xSemaphoreGiveRecursive(s_mx);
  return found;
}

bool archive_remove(const ArchEntry &e) {
  xSemaphoreTakeRecursive(s_mx, portMAX_DELAY);
  bool ok = false;
  for (int i = 0; i < s_count; i++) {
    if (same(s_items[i], e)) {
      memmove(&s_items[i], &s_items[i + 1], sizeof(ArchEntry) * (s_count - i - 1));
      s_count--;
      save();
      ok = true;
      break;
    }
  }
  xSemaphoreGiveRecursive(s_mx);
  return ok;
}

void archive_clear() {
  xSemaphoreTakeRecursive(s_mx, portMAX_DELAY);
  s_count = 0;
  save();
  xSemaphoreGiveRecursive(s_mx);
}

uint32_t archive_rev() { return s_rev; }
