idf_component_register(
    SRCS "main.c" "BME280_ESP32_Config.c" "mqtt_config.c"
    INCLUDE_DIRS "." ".." "../api"
    PRIV_REQUIRES esp_driver_i2c mqtt esp_wifi nvs_flash
)
