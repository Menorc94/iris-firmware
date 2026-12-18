#pragma once
// Stato condiviso tra il task di rete (core 0) e l'interfaccia (core 1).
// Tutto l'accesso passa da model_lock()/model_unlock().
#include <Arduino.h>

#define SLOT_EXT    4        // bobina esterna (senza AMS)
#define SLOT_COUNT  5        // 0..3 = AMS A1..A4, 4 = esterna

struct Slot {
  bool present = false;      // c'è una bobina (secondo la stampante)
  char type[16] = "";        // es. "PLA"
  uint32_t color = 0;        // RGB 0xRRGGBB
  bool known = false;        // grammi impostati dall'utente
  float grams = 0;           // grammi rimasti
  float initial = 0;         // capacità nominale della bobina (es. 1000 g): anelli e barre = grams/initial
};

enum PrintState { PS_UNKNOWN, PS_IDLE, PS_PREPARE, PS_RUNNING, PS_PAUSE, PS_FINISH, PS_FAILED };

struct PrintInfo {
  PrintState state = PS_UNKNOWN;
  char file[64] = "";
  int percent = 0;
  int remaining_min = 0;
  int layer = 0, total_layers = 0;
  float nozzle = 0, nozzle_target = 0, bed = 0, bed_target = 0;
  char task_id[24] = "";
  float job_weight = -1;     // grammi stimati del file (-1 = sconosciuto)
};

// Ultima stampa finita (salvata in NVS, resta dopo un riavvio)
struct LastPrint {
  char file[64] = "";        // vuoto = nessuna
  float grams = -1;          // grammi usati davvero (-1 = peso sconosciuto)
  uint32_t end = 0;          // ora Unix di fine (0 = finita mentre Iris era spenta)
  bool ok = false;           // true completata, false interrotta
};

enum NetState { NET_OFF, NET_WIFI_CONNECTING, NET_PORTAL, NET_LOGIN, NET_MQTT_CONNECTING, NET_ONLINE, NET_ERROR };

struct Model {
  Slot slot[SLOT_COUNT];
  bool ams_present = false;
  int active_slot = -1;      // slot in uso (-1 = nessuno)
  PrintInfo print;
  LastPrint last;
  bool have_printer_data = false;

  float temp = NAN, hum = NAN, pressure = NAN;   // sensore stanza

  NetState net = NET_OFF;
  char net_msg[64] = "";     // dettaglio stato/errore per l'utente
  char ip[16] = "";
  char wifi_ssid[33] = "";
  char printer_name[32] = "";
  bool portal = false;       // hotspot di configurazione attivo
  char setup_msg[48] = "";   // passo della configurazione, mostrato sotto il QR
  int ap_clients = 0;        // telefoni collegati all'hotspot
  bool configured = false;   // Wi-Fi + account + stampante impostati
  bool sensor_ok = false;
  uint32_t rev = 0;          // incrementato a ogni modifica (l'UI ridisegna se cambia)
};

// Eventi dal modello all'interfaccia
// EV_PRINT_ENDED: slot = 1 completata, 0 annullata/fallita
enum UiEventType { EV_SPOOL_INSERTED, EV_PRINT_STARTED, EV_PRINT_ENDED, EV_PORTAL_ON, EV_PORTAL_OFF, EV_CONFIG_SAVED,
                   EV_LANG_CHANGED };
struct UiEvent { UiEventType type; int slot; };

void model_init();
void model_lock();
void model_unlock();
Model &model();               // usare solo con il lock preso
void model_touch();           // segna una modifica (rev++), lock già preso

bool model_pop_event(UiEvent &ev);
void model_push_event(UiEventType t, int slot = -1);

// --- Aggiornamenti dalla stampante (task di rete)
// Nuovo stato di uno slot letto dalla stampante: gestisce rimozione/inserimento.
void model_update_slot(int s, bool present, const char *type, uint32_t color);
void model_set_ams_present(bool present);
void model_update_print_progress();    // applica il consumo grammi alla percentuale corrente
void model_set_job_weights(const char *task_id, const float w[SLOT_COUNT]);
bool model_job_needs_weights(char *task_id, size_t n);   // stampa in corso senza peso stimato?
void model_print_state_changed(PrintState old_state, PrintState new_state);

// --- Azioni utente (interfaccia)
void model_set_spool(int s, float grams, float capacity);  // imposta grammi rimasti e capacità nominale
void model_correct_grams(int s, float grams);              // correzione manuale

// Slot da mostrare come "attivo" nelle schermate (con lock preso)
int model_display_slot();

// Nome del colore più vicino nella lingua attuale (es. "rosso" / "red")
const char *color_name(uint32_t rgb);

// Capacità nominale da usare quando non è nota: 1000 g, o la prima taglia che contiene i grammi
float spool_capacity_for(float grams);

void model_set_last(const LastPrint &l);   // cambia e salva l'ultima stampa finita
void model_save_slots();   // salva su NVS (lock già preso)
