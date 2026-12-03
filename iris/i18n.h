#pragma once
// Lingua di Iris (italiano / inglese). Le scritte sono tutte in i18n_strings.h.
#include <Arduino.h>

enum Lang : uint8_t { LANG_IT = 0, LANG_EN = 1 };

enum StrId : uint16_t {
#define X(id, it, en) id,
#define W(key, it, en)
#include "i18n_strings.h"
#undef X
#undef W
  S__COUNT
};

const char *T(int id);             // scritta nella lingua attuale
Lang i18n_lang();
const char *i18n_code();           // "it" / "en"
bool i18n_parse(const char *code, Lang &out);
void i18n_init();                  // dalla lingua salvata nelle impostazioni (dopo settings_load)
// Cambia lingua: la salva con le altre impostazioni e avvisa l'interfaccia (si ridisegna subito,
// senza riavvio). Si può chiamare da qualsiasi task.
void i18n_change(Lang l);
// Script per le pagine web: const I18N={lang:"it",t:{chiave:["it","en"],...}}
String i18n_web_js();
