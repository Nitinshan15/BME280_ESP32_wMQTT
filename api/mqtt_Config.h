#ifndef MQTT_CONFIG_H
#define MQTT_CONFIG_H


#include "mqtt_client.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "nvs_flash.h"
#include "esp_log.h"

#define WIFI_SSID "NITIN"
#define WIFI_PASS "password@123"
#define MQTT_BROKER_URI "mqtt://10.28.153.211"
#define MQTT_BROKER_PORT 1883

extern esp_mqtt_client_handle_t mqtt_client;

void esp32_wifi_init(void);
void mqtt_app_start(void);

#endif // MQTT_CONFIG_H