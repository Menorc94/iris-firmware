#include "model.h"
#include "i18n.h"
#include "archive.h"
#include "config.h"
#include <Preferences.h>

static Model s_m;
static SemaphoreHandle_t s_mx;
static QueueHandle_t s_events;
static uint8_t s_prompted = 0;   // slot per cui è già stata chiesta la bobina in questa sessione

// Lavoro di stampa in corso: serve a scalare i grammi in modo incrementale
// e a non contarli due volte dopo un riavvio.
struct Job {
  char task_id[24];
  bool active;
  bool have_weights;
  float w[SLOT_COUNT];        // grammi previsti per slot
  float applied[SLOT_COUNT];  // grammi già scalati
};
static Job s_job;
static float s_unsaved = 0;     // grammi scalati non ancora salvati

// Parte persistente di uno slot
struct SlotSave {
  bool present, known;
  char type[16];
  uint32_t color;
  float grams, initial;
};

void model_lock() { xSemaphoreTakeRecursive(s_mx, portMAX_DELAY); }
void model_unlock() { xSemaphoreGiveRecursive(s_mx); }
Model &model() { return s_m; }
void model_touch() { s_m.rev++; }

void model_push_event(UiEventType t, int slot) {
  UiEvent ev{t, slot};
  xQueueSend(s_events, &ev, 0);
}

bool model_pop_event(UiEvent &ev) { return xQueueReceive(s_events, &ev, 0) == pdTRUE; }

void model_save_slots() {
  SlotSave ss[SLOT_COUNT];
  for (int i = 0; i < SLOT_COUNT; i++) {
    Slot &s = s_m.slot[i];
    ss[i].present = s.present;
    ss[i].known = s.known;
    memcpy(ss[i].type, s.type, sizeof(ss[i].type));
    ss[i].color = s.color;
    ss[i].grams = s.grams;
    ss[i].initial = s.initial;
  }
  Preferences p;
  p.begin("spool", false);
  p.putBytes("slots", ss, sizeof(ss));
  p.putBool("ams", s_m.ams_present);
  p.putBytes("job", &s_job, sizeof(s_job));
  p.end();
  s_unsaved = 0;
}

void model_set_last(const LastPrint &l) {
  model_lock();
  s_m.last = l;
  Preferences p;
  p.begin("spool", false);
  p.putBytes("last", &s_m.last, sizeof(s_m.last));
  p.end();
  model_touch();
  model_unlock();
}

void model_init() {
  s_mx = xSemaphoreCreateRecursiveMutex();
  s_events = xQueueCreate(16, sizeof(UiEvent));
  memset(&s_job, 0, sizeof(s_job));

  Preferences p;
  p.begin("spool", true);
  SlotSave ss[SLOT_COUNT];
  if (p.getBytes("slots", ss, sizeof(ss)) == sizeof(ss)) {
    for (int i = 0; i < SLOT_COUNT; i++) {
      Slot &s = s_m.slot[i];
      s.present = ss[i].present;
      s.known = ss[i].known;
      memcpy(s.type, ss[i].type, sizeof(s.type));
      s.type[sizeof(s.type) - 1] = 0;
      s.color = ss[i].color;
      s.grams = ss[i].grams;
      s.initial = ss[i].initial;
    }
  }
  s_m.ams_present = p.getBool("ams", false);
  // Versioni precedenti: 'initial' era il peso inserito (399 g -> anello pieno). Ora è la capacità nominale.
  bool migrate = p.getUChar("capv", 0) < 1;
  if (p.getBytes("job", &s_job, sizeof(s_job)) != sizeof(s_job)) memset(&s_job, 0, sizeof(s_job));
  if (p.getBytes("last", &s_m.last, sizeof(s_m.last)) != sizeof(s_m.last)) s_m.last = LastPrint();
  s_m.last.file[sizeof(s_m.last.file) - 1] = 0;
  p.end();
  if (migrate) {
    for (Slot &s : s_m.slot)
      if (s.known) s.initial = spool_capacity_for(max(s.initial, s.grams));
    model_save_slots();
    Preferences w;
    w.begin("spool", false);
    w.putUChar("capv", 1);
    w.end();
    Serial.println("[bobina] capacità nominali ricalcolate");
  }
  // Bobine già note dalla sessione precedente ma senza grammi: chiedi subito
  for (int i = 0; i < SLOT_COUNT; i++) {
    bool relevant = s_m.ams_present ? i < 4 : i == SLOT_EXT;
    if (relevant && s_m.slot[i].present && !s_m.slot[i].known) {
      s_prompted |= (1 << i);
      model_push_event(EV_SPOOL_INSERTED, i);
    }
  }
  if (s_job.active) {
    float tot = 0;
    for (float w : s_job.w) tot += w;
    if (s_job.have_weights) s_m.print.job_weight = tot;
  }
}

// ------------------------------------------------------------------ slot
void model_update_slot(int s, bool present, const char *type, uint32_t color) {
  if (s < 0 || s >= SLOT_COUNT) return;
  model_lock();
  Slot &sl = s_m.slot[s];
  // Bobina senza tipo impostato: la consideriamo non ancora "pronta"
  if (present && (!type || !type[0])) present = false;

  bool changed = present != sl.present || (present && (strcmp(type, sl.type) != 0 || color != sl.color));
  if (changed) {
    // La bobina precedente è stata tolta (o sostituita): va in archivio
    if (sl.present && sl.known && sl.grams >= 1) archive_add(sl.type, sl.color, sl.grams, sl.initial);
    Serial.printf("[bobina] slot %d: %s -> %s\n", s, sl.present ? sl.type : "(vuoto)", present ? type : "(vuoto)");
    sl.present = present;
    strlcpy(sl.type, present ? type : "", sizeof(sl.type));
    sl.color = present ? color : 0;
    sl.known = false;
    sl.grams = 0;
    sl.initial = 0;
    s_prompted &= ~(1 << s);
    model_save_slots();
    model_touch();
  }
  // Bobina presente con grammi sconosciuti: chiedi all'utente (una volta per sessione)
  if (sl.present && !sl.known && !(s_prompted & (1 << s))) {
    s_prompted |= (1 << s);
    model_push_event(EV_SPOOL_INSERTED, s);
  }
  model_unlock();
}

void model_set_ams_present(bool present) {
  model_lock();
  if (present != s_m.ams_present) {
    Serial.printf("[ams] %s\n", present ? "collegato" : "scollegato");
    s_m.ams_present = present;
    model_save_slots();
    model_touch();
  }
  model_unlock();
}

int model_display_slot() {
  if (!s_m.ams_present) return SLOT_EXT;
  if (s_m.active_slot >= 0 && s_m.active_slot < 4) return s_m.active_slot;
  if (s_m.active_slot == SLOT_EXT) return SLOT_EXT;
  return -1;
}

// ------------------------------------------------------------------ azioni utente
void model_set_spool(int s, float grams, float capacity) {
  model_lock();
  Slot &sl = s_m.slot[s];
  sl.known = true;
  sl.grams = grams;
  sl.initial = capacity >= grams && capacity > 0 ? capacity : spool_capacity_for(grams);
  model_save_slots();
  model_touch();
  model_unlock();
}

void model_correct_grams(int s, float grams) {
  model_lock();
  Slot &sl = s_m.slot[s];
  sl.known = true;
  sl.grams = grams;
  if (sl.initial < grams || sl.initial <= 0) sl.initial = spool_capacity_for(grams);
  model_save_slots();
  model_touch();
  model_unlock();
}

// ------------------------------------------------------------------ stampa e consumo
void model_print_state_changed(PrintState old_state, PrintState st) {
  model_lock();
  PrintInfo &p = s_m.print;
  bool running = st == PS_RUNNING || st == PS_PREPARE || st == PS_PAUSE;
  bool was_running = old_state == PS_RUNNING || old_state == PS_PREPARE || old_state == PS_PAUSE;

  if (running) {
    if (!s_job.active || strcmp(s_job.task_id, p.task_id) != 0) {
      // Stampa nuova
      memset(&s_job, 0, sizeof(s_job));
      strlcpy(s_job.task_id, p.task_id, sizeof(s_job.task_id));
      s_job.active = true;
      p.job_weight = -1;
      Serial.printf("[stampa] nuova stampa, task %s\n", p.task_id);
      model_save_slots();
    }
    if (!was_running) model_push_event(EV_PRINT_STARTED);
  } else if (s_job.active && (st == PS_FINISH || st == PS_FAILED || st == PS_IDLE)) {
    if (st == PS_FINISH) {
      p.percent = 100;
      model_update_print_progress();
    }
    Serial.printf("[stampa] fine (%s)\n", st == PS_FINISH ? "completata" : "interrotta");
    LastPrint l;
    strlcpy(l.file, p.file, sizeof(l.file));
    if (s_job.have_weights) {
      l.grams = 0;
      for (float g : s_job.applied) l.grams += g;
    }
    // Finita mentre Iris era spenta: l'ora vera non si sa
    l.end = was_running ? (uint32_t)time(nullptr) : 0;
    l.ok = st == PS_FINISH;
    model_set_last(l);
    s_job.active = false;
    if (was_running) model_push_event(EV_PRINT_ENDED, st == PS_FINISH ? 1 : 0);
    model_save_slots();
  }
  model_touch();
  model_unlock();
}

bool model_job_needs_weights(char *task_id, size_t n) {
  model_lock();
  bool need = s_job.active && !s_job.have_weights;
  if (need) strlcpy(task_id, s_job.task_id, n);
  model_unlock();
  return need;
}

void model_set_job_weights(const char *task_id, const float w[SLOT_COUNT]) {
  model_lock();
  if (s_job.active && strcmp(s_job.task_id, task_id) == 0) {
    float tot = 0;
    for (int i = 0; i < SLOT_COUNT; i++) {
      s_job.w[i] = w[i];
      tot += w[i];
    }
    s_job.have_weights = true;
    s_m.print.job_weight = tot;
    Serial.printf("[stampa] peso stimato %.1f g\n", tot);
    model_update_print_progress();
    model_save_slots();
    model_touch();
  }
  model_unlock();
}

void model_update_print_progress() {
  model_lock();
  if (s_job.active && s_job.have_weights) {
    int pct = constrain(s_m.print.percent, 0, 100);
    bool changed = false;
    for (int i = 0; i < SLOT_COUNT; i++) {
      float target = s_job.w[i] * pct / 100.0f;
      float d = target - s_job.applied[i];
      if (d > 0.01f) {
        s_job.applied[i] = target;
        Slot &sl = s_m.slot[i];
        if (sl.known) {
          sl.grams -= d;
          if (sl.grams < 0) sl.grams = 0;
        }
        s_unsaved += d;
        changed = true;
      }
    }
    if (changed) model_touch();
    if (s_unsaved >= 2.0f || (changed && pct >= 100)) model_save_slots();
  }
  model_unlock();
}

float spool_capacity_for(float grams) {
  static const int caps[] = CFG_CAPACITIES;
  if (grams <= CFG_DEFAULT_SPOOL_G) return CFG_DEFAULT_SPOOL_G;
  for (int c : caps)
    if (c >= grams) return c;
  return grams;
}

// ------------------------------------------------------------------ nomi colori
struct NamedColor { uint32_t rgb; StrId name; };
static const NamedColor COLORS[] = {
  {0x000000, S_COL_BLACK},  {0xFFFFFF, S_COL_WHITE},  {0x8E9089, S_COL_GREY},
  {0xC0C0C0, S_COL_LIGHT_GREY}, {0x4A4A4A, S_COL_DARK_GREY}, {0xA6A9AA, S_COL_SILVER},
  {0xC12E1F, S_COL_RED},    {0xE00000, S_COL_RED},    {0x800020, S_COL_BURGUNDY},
  {0xFF6A13, S_COL_ORANGE}, {0xF4EE2A, S_COL_YELLOW}, {0xFFD700, S_COL_YELLOW},
  {0xE4BD68, S_COL_GOLD},   {0xF7E6DE, S_COL_BEIGE},  {0xD8C8A0, S_COL_SAND},
  {0x9D432C, S_COL_BROWN},  {0x5C3A1E, S_COL_DARK_BROWN},
  {0x00AE42, S_COL_GREEN},  {0x0B6623, S_COL_DARK_GREEN}, {0xA3D82E, S_COL_LIME},
  {0x7FB8A4, S_COL_SAGE},
  {0x0A2989, S_COL_BLUE},   {0x0040D0, S_COL_BLUE},   {0x1B2A4A, S_COL_NAVY},
  {0x0086D6, S_COL_AZURE},  {0x7EC8E3, S_COL_LIGHT_BLUE}, {0x00C8C8, S_COL_CYAN},
  {0x5E43B7, S_COL_PURPLE}, {0xB39DDB, S_COL_LILAC},  {0xEC008C, S_COL_MAGENTA},
  {0xF55A74, S_COL_PINK},   {0xF9B4C8, S_COL_LIGHT_PINK},
};

const char *color_name(uint32_t rgb) {
  int r = (rgb >> 16) & 0xFF, g = (rgb >> 8) & 0xFF, b = rgb & 0xFF;
  long best = LONG_MAX;
  StrId name = S_COL_GREY;
  for (const auto &c : COLORS) {
    int cr = (c.rgb >> 16) & 0xFF, cg = (c.rgb >> 8) & 0xFF, cb = c.rgb & 0xFF;
    long rm = (r + cr) / 2;  // distanza "redmean", più vicina alla percezione umana
    long dr = r - cr, dg = g - cg, db = b - cb;
    long d = ((512 + rm) * dr * dr >> 8) + 4 * dg * dg + ((767 - rm) * db * db >> 8);
    if (d < best) { best = d; name = c.name; }
  }
  return T(name);
}
