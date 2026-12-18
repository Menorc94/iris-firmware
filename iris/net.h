#pragma once
// Task di rete (core 0): Wi-Fi, ora NTP, hotspot di configurazione, cloud Bambu e MQTT.

void net_start();
// Richieste dall'interfaccia (thread-safe)
void net_request_portal(bool on);
void net_request_reset();     // cancella la configurazione e riavvia
bool net_time_synced();       // ora vera (NTP) ricevuta
