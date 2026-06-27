# Energieleser Task

A simple ESP32 application that reads temperature, pressure, and humidity from a BME280 sensor and publishes the values over MQTT.

## Hardware Used

- ESP32 Dev Board (ESP32-D0WD-V3)
- BME280 Sensor

The BME280 was chosen because it is an industry-standard sensor that can measure temperature, pressure, and humidity from a single, very small device. It uses the reliable I2C communication protocol to send data. Additionally, because this project requires direct register mapping, the sensor is seems ideal and its datasheet is publicly available and easier to configure.

## Pin Connections

- ESP32 3V3 -> BME280 VCC
- ESP32 GND -> BME280 GND
- ESP32 GPIO21 -> BME280 SDA
- ESP32 GPIO22 -> BME280 SCL

## MQTT Configuration

First, set the Wi-Fi and MQTT details in `api/mqtt_Config.h`:

- `WIFI_SSID`
- `WIFI_PASS`
- `MQTT_BROKER_URI`
- `MQTT_BROKER_PORT`

Once the configuration above is complete, start the broker.

## How to Build and Run

From the project root, use the following ESP-IDF commands:

```powershell
idf.py build
idf.py flash
idf.py monitor
```

## Failure Handling

- If I2C bus initialization fails, the app logs an error and aborts startup.
- An error is logged if the ESP32 is unable to read the values of the registers.
- A warning is logged if the temperature sensor values are out of range.

## HW Signal Verification

A logic analyzer can be used to verify the I2C signals on SDA and SCL. It is very useful for debugging. For example, it can be used if the sensor is not responding or to confirm that the sensor address is being read correctly.

## Task Completion Duration

It took me roughly 6 to 6.5 hours to complete this task, excluding the time taken for environment configuration. I encountered many blockers with the ESP-IDF configuration on my PC and also with the MQTT configuration. Also, I spent more time on the Wi-Fi/MQTT setup than expected, which caused me to go beyond the time limit.
