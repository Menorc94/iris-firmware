#pragma once
// Widget iPhone: stato di Iris inviato a ntfy.sh (servizio gratuito, senza account).
// Si accende in Info -> Widget iPhone o su iris.local; di default è spento.
#include <Arduino.h>

void widget_start();            // task di invio (core 0), dopo net_start()
void widget_set_enabled(bool on);   // salva la scelta e, se acceso, invia subito
void widget_send_now();         // invio appena possibile (es. dopo averlo acceso)

struct WidgetStatus {
  bool enabled;
  uint32_t last_ok;             // ora Unix dell'ultimo invio riuscito (0 = mai)
  int last_code;                // ultimo codice HTTP (o <0 errore di rete), 0 = nessun tentativo
};
WidgetStatus widget_status();
bool widget_busy();             // invio in corso (l'OTA aspetta: serve la memoria)
