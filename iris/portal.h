#pragma once
// Hotspot di configurazione + pagina web unica (captive portal), servita su http://192.168.4.1
//
// La pagina invia tutto con un solo "Collega"; la scheda esegue i passi (Wi-Fi, login Bambu,
// eventuale codice email, scelta stampante) e la pagina ne segue lo stato con /api/status.
#include <Arduino.h>

void portal_start();          // avvia AP + DNS + web server (Wi-Fi in modalità AP+STA)
void portal_stop();
bool portal_active();
void portal_loop();           // da chiamare spesso nel task di rete
const char *portal_ap_password();
bool portal_should_close();   // configurazione finita: il task di rete può chiudere l'hotspot
bool portal_idle();           // nessuna configurazione in corso
