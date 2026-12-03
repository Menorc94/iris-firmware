#pragma once
// Archivio delle bobine tolte, salvato in NVS (memoria permanente).
#include <Arduino.h>

struct ArchEntry {
  char type[16];
  uint32_t color;     // RGB
  float grams;        // grammi rimasti quando è stata tolta
  float initial;      // capacità nominale della bobina (es. 1000 g)
  uint32_t when;      // epoch (s) in cui è stata archiviata
};

void archive_init();
void archive_add(const char *type, uint32_t color, float grams, float initial);
int archive_count();
bool archive_get(int i, ArchEntry &out);
// Cerca le bobine con tipo e colore uguali; restituisce quante (copiate in out, max n)
int archive_find(const char *type, uint32_t color, ArchEntry *out, int n);
// Rimuove la voce identica a e (se esiste ancora)
bool archive_remove(const ArchEntry &e);
void archive_clear();
uint32_t archive_rev();   // cambia a ogni modifica
