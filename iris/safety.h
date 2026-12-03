#pragma once
// Iris a prova di blocco: contatore degli avvii non riusciti, ripristino di emergenza,
// watchdog dell'interfaccia e controllo che il task di rete non sia fermo.

// All'inizio del setup(), prima di leggere la configurazione. Conta l'avvio; dopo 3 avvii di
// fila che non arrivano all'orologio cancella la configurazione (si riparte dal telefono).
void safety_boot();
// Dopo display_init(): dito sullo schermo per 5 s all'accensione -> "Ripristino…".
void safety_emergency_check();
// Alla fine del setup(): watchdog sul loop dell'interfaccia.
void safety_start_watchdog();
// Dal loop(): on_clock = orologio visibile senza niente sopra.
void safety_loop(bool on_clock);
// Dal task di rete, a ogni giro.
void safety_net_alive();
// Riavvio voluto (reset, aggiornamento): non conta come avvio non riuscito.
void safety_restart();
