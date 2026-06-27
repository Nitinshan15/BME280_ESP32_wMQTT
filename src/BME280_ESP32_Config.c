#include "api/BME280_ESP32_Config.h"
#include "driver/i2c_master.h"
#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// Global handles for the modern I2C driver object layer
static i2c_master_bus_handle_t bus_handle;
static i2c_master_dev_handle_t dev_handle;


// Global calibration data structure
bme280_calib_data_t calib;

esp_err_t esp32_i2c_master_init(void) {
    i2c_master_bus_config_t bus_config = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .i2c_port = I2C_NUM_0,
        .scl_io_num = GPIO_NUM_22,
        .sda_io_num = GPIO_NUM_21,
        .flags.enable_internal_pullup = true,
    };

    esp_err_t ret = i2c_new_master_bus(&bus_config, &bus_handle);
    if (ret != ESP_OK) {
        ESP_LOGE("BME280", "Failed to create I2C bus: %s", esp_err_to_name(ret));
        return ret;
    }

    i2c_device_config_t dev_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = BME280_SENSOR_ADDR,
        .scl_speed_hz = 100000,               // Standard 100kHz I2C speed
    };

    ret = i2c_master_bus_add_device(bus_handle, &dev_config, &dev_handle);
    if (ret != ESP_OK) {
        ESP_LOGE("BME280", "Failed to add I2C device: %s", esp_err_to_name(ret));
        return ret;
    }

    return ESP_OK;
}

void bme280_init(void) {
    // Reset the BME280 sensor
    bme280_write_register(BME280_RESET, 0xB6);
    vTaskDelay(pdMS_TO_TICKS(100)); // Wait for the sensor to reset

    // Configure the BME280 sensor
    bme280_write_register(BME280_CTRL_HUM, 0x01);  // Humidity oversampling x1
    bme280_write_register(BME280_CTRL_MEAS, 0x27); // Normal mode, temp and pressure oversampling x1    
    bme280_write_register(BME280_CONFIG, 0xA0);     // Standby time 1000ms, filter off
}

void bme280_write_register(uint8_t reg_addr, uint8_t data) {
    uint8_t buf[2] = { reg_addr, data };
    
    esp_err_t ret = i2c_master_transmit(
        dev_handle,
        buf,
        sizeof(buf),
        pdMS_TO_TICKS(1000)
    );
    if (ret != ESP_OK) {
        ESP_LOGE("BME280", "I2C write failed: %s", esp_err_to_name(ret));
    }
}

bool bme280_read_registers(uint8_t reg_addr, uint8_t *data, size_t len) {
    if (len == 0 || data == NULL) {
        ESP_LOGW("BME280", "Invalid read buffer or length");
        return false;
    }

    esp_err_t ret = i2c_master_transmit_receive(
        dev_handle,
        &reg_addr,
        1,
        data,
        len,
        pdMS_TO_TICKS(1000)
    );
    if (ret != ESP_OK) {
        ESP_LOGE("BME280", "I2C read failed: %s", esp_err_to_name(ret));
        return false;
    }
    return true;
}



void bme280_read_calibration_data(void){
    uint8_t calib_1[26];
    uint8_t calib_2[7];

    // 1. Read first block (Temp & Pressure) starting at register 0x88
    bme280_read_registers(BME280_REG_CALIB_00, calib_1, 26);

    calib.dig_T1 = (uint16_t)((calib_1[1] << 8) | calib_1[0]);
    calib.dig_T2 = (int16_t)((calib_1[3] << 8) | calib_1[2]);
    calib.dig_T3 = (int16_t)((calib_1[5] << 8) | calib_1[4]);

    calib.dig_P1 = (uint16_t)((calib_1[7] << 8) | calib_1[6]);
    calib.dig_P2 = (int16_t)((calib_1[9] << 8) | calib_1[8]);
    calib.dig_P3 = (int16_t)((calib_1[11] << 8) | calib_1[10]);
    calib.dig_P4 = (int16_t)((calib_1[13] << 8) | calib_1[12]);
    calib.dig_P5 = (int16_t)((calib_1[15] << 8) | calib_1[14]);
    calib.dig_P6 = (int16_t)((calib_1[17] << 8) | calib_1[16]);
    calib.dig_P7 = (int16_t)((calib_1[19] << 8) | calib_1[18]);
    calib.dig_P8 = (int16_t)((calib_1[21] << 8) | calib_1[20]);
    calib.dig_P9 = (int16_t)((calib_1[23] << 8) | calib_1[22]);
    calib.dig_H1 = calib_1[25]; // Register 0xA1

    // 2. Read second block (Humidity) starting at register 0xE1
    bme280_read_registers(BME280_REG_CALIB_26, calib_2, 7);

    calib.dig_H2 = (int16_t)((calib_2[1] << 8) | calib_2[0]);
    calib.dig_H3 = calib_2[2];
    
    calib.dig_H4 = (int16_t)((((int16_t)calib_2[3]) << 4) |(calib_2[4] & 0x0F));
    calib.dig_H5 = (int16_t)((((int16_t)calib_2[5]) << 4) |((calib_2[4] >> 4) & 0x0F));
    calib.dig_H6 = (int8_t)calib_2[6];
}



/*---------------------From DataSheet--------------------------------------*/

// Returns temperature in DegC, resolution is 0.01 DegC. Output value of “5123” equals 51.23 DegC.
// t_fine carries fine temperature as global value
BME280_S32_t t_fine;
BME280_S32_t BME280_compensate_T_int32(BME280_S32_t adc_T)
{
BME280_S32_t var1, var2, T;
var1 = ((((adc_T>>3) - ((BME280_S32_t)calib.dig_T1<<1))) * ((BME280_S32_t)calib.dig_T2)) >> 11;
var2 = (((((adc_T>>4) - ((BME280_S32_t)calib.dig_T1)) * ((adc_T>>4) - ((BME280_S32_t)calib.dig_T1)))>> 12) * ((BME280_S32_t)calib.dig_T3)) >> 14;
t_fine = var1 + var2;
T = (t_fine * 5 + 128) >> 8;
return T;
}

// Returns pressure in Pa as unsigned 32 bit integer in Q24.8 format (24 integer bits and 8 fractional bits).
// Output value of “24674867” represents 24674867/256 = 96386.2 Pa = 963.862 hPa
BME280_U32_t BME280_compensate_P_int64(BME280_S32_t adc_P)
{
BME280_S64_t var1, var2, p;
var1 = ((BME280_S64_t)t_fine) - 128000;
var2 = var1 * var1 * (BME280_S64_t)calib.dig_P6;
var2 = var2 + ((var1*(BME280_S64_t)calib.dig_P5)<<17);
var2 = var2 + (((BME280_S64_t)calib.dig_P4)<<35);
var1 = ((var1 * var1 * (BME280_S64_t)calib.dig_P3)>>8) + ((var1 * (BME280_S64_t)calib.dig_P2)<<12);
var1 = (((((BME280_S64_t)1)<<47)+var1))*((BME280_S64_t)calib.dig_P1)>>33;
if (var1 == 0)
 {
 return 0; // avoid exception caused by division by zero
 }
p = 1048576-adc_P;
p = (((p<<31)-var2)*3125)/var1;
var1 = (((BME280_S64_t)calib.dig_P9) * (p>>13) * (p>>13)) >> 25;
var2 = (((BME280_S64_t)calib.dig_P8) * p) >> 19;
p = ((p + var1 + var2) >> 8) + (((BME280_S64_t)calib.dig_P7)<<4);
return (BME280_U32_t)p;
}


// Returns humidity in %RH as unsigned 32 bit integer in Q22.10 format (22 integer and  fractional bits).
// Output value of “47445” represents 47445/1024 = 46.333 %RH
BME280_U32_t bme280_compensate_H_int32(BME280_S32_t adc_H)
{
BME280_S32_t v_x1_u32r;

v_x1_u32r = (t_fine - ((BME280_S32_t)76800));

v_x1_u32r = (((((adc_H << 14) - (((BME280_S32_t)calib.dig_H4) << 20) - (((BME280_S32_t)calib.dig_H5) *
v_x1_u32r)) + ((BME280_S32_t)16384)) >> 15) * (((((((v_x1_u32r *
((BME280_S32_t)calib.dig_H6)) >> 10) * (((v_x1_u32r * ((BME280_S32_t)calib.dig_H3)) >> 11) +
((BME280_S32_t)32768))) >> 10) + ((BME280_S32_t)2097152)) * ((BME280_S32_t)calib.dig_H2) +
8192) >> 14));
v_x1_u32r = (v_x1_u32r - (((((v_x1_u32r >> 15) * (v_x1_u32r >> 15)) >> 7) * ((BME280_S32_t)calib.dig_H1)) >> 4));
v_x1_u32r = (v_x1_u32r < 0 ? 0 : v_x1_u32r);
v_x1_u32r = (v_x1_u32r > 419430400 ? 419430400 : v_x1_u32r);
return (BME280_U32_t)(v_x1_u32r>>12);
}

/*  ---------------------End of DataSheet--------------------------------------*/

// Read raw ADC values from the sensor
bool bme280_read_TempPresHumid_registers(BME280_S32_t *adc_T, BME280_S32_t *adc_P, BME280_S32_t *adc_H) {
    uint8_t data[8];
    
    // Read 8 bytes starting from PRESS_MSB (0xF7)
    // Data layout: PRESS_MSB, PRESS_LSB, PRESS_XLSB, TEMP_MSB, TEMP_LSB, TEMP_XLSB, HUM_MSB, HUM_LSB
    if (!bme280_read_registers(BME280_PRESS_MSB, data, 8)) {
        ESP_LOGW("BME280", "Failed to read ADC values");
        return false;
    }
    else {
    
    // Extract pressure ADC value (20-bit)
    *adc_P = (BME280_S32_t)((data[0] << 12) | (data[1] << 4) | (data[2] >> 4));
    
    // Extract temperature ADC value (20-bit)
    *adc_T = (BME280_S32_t)((data[3] << 12) | (data[4] << 4) | (data[5] >> 4));
    
    // Extract humidity ADC value (16-bit)
    *adc_H = (BME280_S32_t)((data[6] << 8) | data[7]);

    return true;

    }
}

// Read and calibrate sensor data
bool bme280_get_readings(bme280_readings_t *readings) {
    BME280_S32_t adc_T, adc_P, adc_H;
    BME280_S32_t temp_comp;
    BME280_U32_t press_comp, hum_comp;
    
    if (readings == NULL) {
        ESP_LOGW("BME280", "Invalid readings pointer");
        return false;
    }

    // Read raw ADC values
    if (!bme280_read_TempPresHumid_registers(&adc_T, &adc_P, &adc_H)) {
        return false;
    }

    else{
    // Compensate temperature first (required for pressure and humidity)
    temp_comp = BME280_compensate_T_int32(adc_T);
    readings->temperature = (double)temp_comp / 100.0;  // Convert to °C
    
    // Compensate pressure (depends on t_fine from temperature calculation)
    press_comp = BME280_compensate_P_int64(adc_P);
    readings->pressure = (double)press_comp / 25600.0;  // Convert to hPa (Q24.8 format)
    
    // Compensate humidity (depends on t_fine from temperature calculation)
    hum_comp = bme280_compensate_H_int32(adc_H);
    readings->humidity = (double)hum_comp / 1024.0;  // Convert to %RH (Q22.10 format)

    if (readings->temperature < -40.0 || readings->temperature > 85.0) {
        ESP_LOGW("BME280", "Out-of-range temperature: %.2f C", readings->temperature);
        return false;
    }
    return true;
    }
}

// Print sensor readings to console
void bme280_print_readings(bme280_readings_t *readings) {

    ESP_LOGI("BME280", "========== BME280 Sensor Readings ==========");
    ESP_LOGI("BME280", "Temperature: %.2f °C", readings->temperature);
    ESP_LOGI("BME280", "Pressure:    %.2f hPa", readings->pressure);
    ESP_LOGI("BME280", "Humidity:    %.2f %%RH", readings->humidity);
    ESP_LOGI("BME280", "===========================================");
}
