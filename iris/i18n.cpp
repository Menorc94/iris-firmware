#include "i18n.h"
#include "model.h"
#include "settings.h"
#include <ArduinoJson.h>

struct Pair { const char *it, *en; };

static const Pair STRINGS[S__COUNT] = {
#define X(id, it, en) {it, en},
#define W(key, it, en)
#include "i18n_strings.h"
#undef X
#undef W
};

struct WebStr { const char *key, *it, *en; };
static const WebStr WEB[] = {
#define X(id, it, en)
#define W(key, it, en) {#key, it, en},
#include "i18n_strings.h"
#undef X
#undef W
};

static volatile Lang s_lang = LANG_IT;

const char *T(int id) {
  if (id < 0 || id >= S__COUNT) return "?";
  return s_lang == LANG_EN ? STRINGS[id].en : STRINGS[id].it;
}

Lang i18n_lang() { return s_lang; }
const char *i18n_code() { return s_lang == LANG_EN ? "en" : "it"; }

bool i18n_parse(const char *code, Lang &out) {
  if (!code) return false;
  if (!strcmp(code, "it")) { out = LANG_IT; return true; }
  if (!strcmp(code, "en")) { out = LANG_EN; return true; }
  return false;
}

void i18n_init() {
  Lang l = LANG_IT;   // nessuna scelta (primo avvio, ripristino): italiano finché non si sceglie
  i18n_parse(settings().lang.c_str(), l);
  s_lang = l;
}

void i18n_change(Lang l) {
  bool changed = l != s_lang || settings().lang != (l == LANG_EN ? "en" : "it");
  s_lang = l;
  if (!changed) return;
  settings().lang = i18n_code();
  settings_save();
  Serial.printf("[lingua] %s\n", i18n_code());
  model_push_event(EV_LANG_CHANGED);
}

String i18n_web_js() {
  JsonDocument d;
  d["lang"] = i18n_code();
  JsonObject t = d["t"].to<JsonObject>();
  for (const WebStr &w : WEB) {
    JsonArray a = t[w.key].to<JsonArray>();
    a.add(w.it);
    a.add(w.en);
  }
  String json;
  serializeJson(d, json);
  return "const I18N=" + json + ";";
}
