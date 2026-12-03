#pragma once
// Lettura dello stato della stampante via MQTT cloud Bambu (solo sottoscrizione).
#include <Arduino.h>

enum MqttResult { MQTT_OK, MQTT_AUTH_FAILED, MQTT_NET_FAILED };

void bambu_mqtt_init();
MqttResult bambu_mqtt_connect(const String &region, const String &uid, const String &token, const String &serial);
bool bambu_mqtt_connected();
void bambu_mqtt_loop();
void bambu_mqtt_disconnect();
uint32_t bambu_mqtt_last_msg_ms();   // millis() dell'ultimo messaggio ricevuto
