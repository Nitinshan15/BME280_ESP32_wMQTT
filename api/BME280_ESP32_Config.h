#ifndef BME280_ESP32_CONFIG_H
#define BME280_ESP32_CONFIG_H

#include <stdint.h>
#include <stddef.h>
#include "driver/i2c_master.h"
#include "esp_log.h"

#define BME280_CHIP_ID          0xD0
#define BME280_RESET            0xE0
#define BME280_CTRL_MEAS        0xF4
#define BME280_CTRL_HUM         0xF2
#define BME280_STATUS           0xF3  //Not used because of 1 secondn delay
#define BME280_CONFIG           0xF5
#define BME280_PRESS_MSB        0xF7


#define BME280_ADDRESS_SDO_GND      0x76
#define BME280_ADDRESS_SDO_VDDIO    0x77

#define BME280_REG_CALIB_00    0x88     /* 26 bytes: 0x88–0xA1, trim T1–P9 */
#define BME280_REG_CALIB_26    0xE1     /* 16 bytes: 0xE1–0xF0, trim H1–H6 */

/* For calibration - Variables are from Bosch Datasheet */
typedef int32_t BME280_S32_t;
typedef uint32_t BME280_U32_t;
typedef int64_t BME280_S64_t;
typedef uint64_t BME280_U64_t;

#define I2C_MASTER_NUM             I2C_NUM_0    // Use ESP32 Hardware I2C block 0
#define I2C_MASTER_SDA_IO          21           // GPIO pin for SDA
#define I2C_MASTER_SCL_IO          22           // GPIO pin for SCL
#define I2C_MASTER_FREQ_HZ         100000       // 100kHz I2C clock (Standard Mode)
#define BME280_SENSOR_ADDR         0x76         // BME280 I2C Address


typedef struct {
    uint16_t dig_T1;
    int16_t  dig_T2;
    int16_t  dig_T3;

    uint16_t dig_P1;
    int16_t  dig_P2;
    int16_t  dig_P3;
    int16_t  dig_P4;
    int16_t  dig_P5;
    int16_t  dig_P6;
    int16_t  dig_P7;
    int16_t  dig_P8;
    int16_t  dig_P9;

    uint8_t  dig_H1;
    int16_t  dig_H2;
    uint8_t  dig_H3;
    int16_t  dig_H4;
    int16_t  dig_H5;
    int8_t   dig_H6;
} bme280_calib_data_t;

typedef struct {
    double temperature;  // °C
    double pressure;     // hPa
    double humidity;     // %RH
} bme280_readings_t;

extern bme280_calib_data_t calib; 


void bme280_init(void);
esp_err_t esp32_i2c_master_init(void);
void bme280_write_register(uint8_t reg_addr, uint8_t data);
bool bme280_read_registers(uint8_t reg_addr, uint8_t *data, size_t len);
void bme280_read_calibration_data(void);

BME280_S32_t BME280_compensate_T_int32(BME280_S32_t adc_T);
BME280_U32_t BME280_compensate_P_int64(BME280_S32_t adc_P);
BME280_U32_t bme280_compensate_H_int32(BME280_S32_t adc_H);

bool bme280_read_TempPresHumid_registers(BME280_S32_t *adc_T, BME280_S32_t *adc_P, BME280_S32_t *adc_H);
bool bme280_get_readings(bme280_readings_t *readings);
void bme280_print_readings(bme280_readings_t *readings);

#endif

