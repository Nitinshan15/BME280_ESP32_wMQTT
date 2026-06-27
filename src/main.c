#include "api/BME280_ESP32_Config.h"
#include "api/mqtt_Config.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "nvs_flash.h"
#include "mqtt_client.h"
#include "esp_err.h"



void app_main(void) {

    /* Initialize the ESP32 and BME280 sensor */

    esp_err_t ret = esp32_i2c_master_init();

    if (ret != ESP_OK) {
        ESP_LOGE("BME280", "I2C initialization failed, aborting startup: %s", esp_err_to_name(ret));
        return;
    }

    bme280_init();
    bme280_read_calibration_data();
    esp32_wifi_init();

    while (1) {
        
        bme280_readings_t readings;
        
        if (!bme280_get_readings(&readings)) {
            ESP_LOGW("BME280", "Skipping publish because sensor read failed");
        }

        else {
            bme280_print_readings(&readings);        

            char payload[128];
            snprintf(payload, sizeof(payload),
                 "{\"temperature\":%.2f,\"pressure\":%.2f,\"humidity\":%.2f}",
                 readings.temperature, readings.pressure, readings.humidity);

            if (mqtt_client != NULL) {
            esp_mqtt_client_publish(mqtt_client, "sensor/bme280", payload, 0, 1, 0);

            /* Can be improved : Add error handling for MQTT publish and send error message if sensor fails */
       
            }
        }

        /* As per Requirement , implemented a delay of 1 second*/
         vTaskDelay(pdMS_TO_TICKS(1000));
    }
}