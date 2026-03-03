#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "semaphore_mutex.h"
#include "driver/i2c.h"
#include "esp_log.h"
#include "lis3dh/lis3dh_reg.h"
#include "lis3dh/lis3dh.h"
static const char *TAG = "lis3dht";
static int32_t Lis3dhWrite(void *handle, uint8_t reg, const uint8_t *bufp, uint16_t len);
static int32_t Lis3dhRead(void *handle, uint8_t reg, uint8_t *bufp, uint16_t len);
static void Lis3dhTask(void *parameters);

Lis3dh_t Lis3dh = {0x00};

void Lis3dhInit(void)
{
    xTaskCreate(Lis3dhTask, "Ept_Lis2dw12", 1024 * 6, NULL, 4, NULL);
}
static void Lis3dhTask(void *parameters)
{
    stmdev_ctx_t devCtx;
    lis3dh_reg_t reg;
    uint8_t whoAmI   = 0;
    devCtx.write_reg = Lis3dhWrite;
    devCtx.read_reg  = Lis3dhRead;
    devCtx.handle    = NULL;
    //* Wait sensor boot time
    vTaskDelay(20);
    //* Check Device ID
    lis3dh_device_id_get(&devCtx, &whoAmI);
    printf("WhoAmI : 0x%x \n", whoAmI);
    if (whoAmI != LIS3DH_ID)
    {
        printf("Device is not found");
    }
    //* Enable Block Data Update. */
    lis3dh_block_data_update_set(&devCtx, PROPERTY_ENABLE);
    //* Enable temperature sensor. */
    lis3dh_aux_adc_set(&devCtx, LIS3DH_AUX_ON_TEMPERATURE);
    //* Set Output Data Rate to 1Hz. */
    lis3dh_data_rate_set(&devCtx, LIS3DH_ODR_1Hz);
    //* Set full scale to 2g. */
    lis3dh_full_scale_set(&devCtx, LIS3DH_2g);
    //* Set device in continuous mode with 12 bit resol. */
    lis3dh_operating_mode_set(&devCtx, LIS3DH_HR_12bit);
    //* Read output only if new value available */
    while (1)
    {
        lis3dh_xl_data_ready_get(&devCtx, &reg.byte);
        if (reg.byte)
        {
            //* Acceleration Values
            memset(Lis3dh.dataRawAcceleration, 0x00, 3 * sizeof(int16_t));
            lis3dh_acceleration_raw_get(&devCtx, &Lis3dh.dataRawAcceleration);
            //* Convert RAW acceleration to Mg
            Lis3dh.accelerationMg[0] = lis3dh_from_fs2_hr_to_mg(Lis3dh.dataRawAcceleration[0]);
            Lis3dh.accelerationMg[1] = lis3dh_from_fs2_hr_to_mg(Lis3dh.dataRawAcceleration[1]);
            Lis3dh.accelerationMg[2] = lis3dh_from_fs2_hr_to_mg(Lis3dh.dataRawAcceleration[2]);
            //* Concerting Mg To m/s^2
            Lis3dh.accelerationMpss[0] = convert_mg_to_meter_per_second_squared(Lis3dh.accelerationMg[0]);
            Lis3dh.accelerationMpss[1] = convert_mg_to_meter_per_second_squared(Lis3dh.accelerationMg[1]);
            Lis3dh.accelerationMpss[2] = convert_mg_to_meter_per_second_squared(Lis3dh.accelerationMg[2]);
            ESP_LOGI(TAG, "X Acceleration Values:  %.2f", Lis3dh.accelerationMpss[0]);
            ESP_LOGI(TAG, "Y Acceleration Values:  %.2f", Lis3dh.accelerationMpss[1]);
            ESP_LOGI(TAG, "Z Acceleration Values:  %.2f", Lis3dh.accelerationMpss[2]);
        }
        lis3dh_temp_data_ready_get(&devCtx, &reg.byte);
        if (reg.byte)
        {
            memset(&Lis3dh.temperatureRaw, 0, sizeof(int16_t));
            // //* Temperature Values
            lis3dh_temperature_raw_get(&devCtx, &Lis3dh.temperatureRaw);
            ESP_LOGI(TAG, "Temperature  Values in celcius: %.2f\n", lis3dh_from_lsb_lp_to_celsius(Lis3dh.temperatureRaw));
        }

        vTaskDelay(1000 / portTICK_RATE_MS);
    }
}
static int32_t Lis3dhWrite(void *handle, uint8_t reg_addr, const uint8_t *bufp, uint16_t len)
{
    ESP_LOGD(TAG, "Register Address: %X, Buffer: %X, Length: %u", reg_addr, *bufp, len);
    get_I2c_lock(NULL);
    uint8_t slave_addr   = 0x18;
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (slave_addr << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, reg_addr, true);
    i2c_master_write(cmd, bufp, len, true);
    i2c_master_stop(cmd);
    esp_err_t ret = i2c_master_cmd_begin(I2C_NUM_0, cmd, 1000 / portTICK_RATE_MS);
    i2c_cmd_link_delete(cmd);
    return_I2c_lock(NULL);
    return ret;
}

static int32_t Lis3dhRead(void *handle, uint8_t reg_addr, uint8_t *bufp, uint16_t len)
{
    get_I2c_lock(NULL);
    uint8_t slave_addr   = 0x18;
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (slave_addr << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, reg_addr | 0x80, true);  // Setting MSb to 1 for multiple byte read
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (slave_addr << 1) | I2C_MASTER_READ, true);
    for (int index = 0; index < (len - 1); index++)
    {
        i2c_master_read_byte(cmd, bufp + index, I2C_MASTER_ACK);
    }
    i2c_master_read_byte(cmd, bufp + (len - 1), I2C_MASTER_NACK);
    i2c_master_stop(cmd);
    esp_err_t ret = i2c_master_cmd_begin(0, cmd, 1000 / portTICK_RATE_MS);
    i2c_cmd_link_delete(cmd);
    return_I2c_lock(NULL);
    return ret;
}
void Lis3dhGetTemperature(float *temp)
{
    //* Get the Temperature in Celsius
    *temp = lis3dh_from_lsb_lp_to_celsius(Lis3dh.temperatureRaw);
}
void Lis3dhGetLis3dxyzAxisAcceleration(float *getReading)
{
    //* Get the Acceleration in meter per second square
    getReading[0] = Lis3dh.accelerationMpss[0];
    getReading[1] = Lis3dh.accelerationMpss[1];
    getReading[2] = Lis3dh.accelerationMpss[2];
}
