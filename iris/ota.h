#pragma once
// Aggiornamento del firmware via Wi-Fi dall'ultima release GitHub (CFG_OTA_REPO).
#include <Arduino.h>

enum OtaPhase { OTA_IDLE, OTA_CHECKING, OTA_LATEST, OTA_DOWNLOADING, OTA_DONE, OTA_FAILED };

struct OtaStatus {
  OtaPhase phase;
  int percent;          // 0..100 durante il download
  char version[24];     // versione trovata su GitHub (senza "v")
};

void ota_start();             // controlla GitHub e, se serve, aggiorna (in un task separato)
OtaStatus ota_status();
void ota_loop();              // dal loop(): conferma il firmware nuovo dopo un avvio riuscito

// Durante l'aggiornamento il task di rete chiude la connessione a Bambu per liberare memoria
bool ota_pause_requested();
void ota_pause_ack(bool paused);
