#pragma once
// Interfaccia: 5 schermate scorrevoli (orologio, stampa, filamento, archivio, impostazioni)

void ui_init(bool first_boot);   // first_boot: mostra l'animazione di benvenuto
void ui_loop();   // eventi dal modello e aggiornamento schermate
bool ui_clock_visible();   // orologio a schermo, senza finestre o configurazione sopra
