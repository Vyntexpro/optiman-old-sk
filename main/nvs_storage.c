/* Non-Volatile Storage (NVS) Read and Write */
#include "nvs_storage.h"
#include "driver/gpio.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs.h"
#include "nvs_flash.h"
#include <stdio.h>

#define STORAGE_NAMESPACE "dev_status"
size_t card_size = 5;

/* Write to NVS */
esp_err_t write_to_nvs(uint8_t *card, char *card_name, int8_t status, char *status_name)
{
    esp_err_t err;
    nvs_handle_t my_handle;

    // Open
    err = nvs_open(STORAGE_NAMESPACE, NVS_READWRITE, &my_handle);
    if (err != ESP_OK)
        return err;

    // Write
    err = nvs_set_blob(my_handle, card_name, card, card_size);
    if (err != ESP_OK)
        return err;
    err = nvs_set_i8(my_handle, status_name, status);
    if (err != ESP_OK)
        return err;

    // Commit
    err = nvs_commit(my_handle);
    if (err != ESP_OK)
        return err;

    // Close
    nvs_close(my_handle);
    return ESP_OK;
}

/* Write to NVS */
esp_err_t write_to_nvs_single(int16_t value, char *value_name)
{
    esp_err_t err;
    nvs_handle_t my_handle;

    // Open
    err = nvs_open(STORAGE_NAMESPACE, NVS_READWRITE, &my_handle);
    if (err != ESP_OK)
        return err;

    // Write
    err = nvs_set_i16(my_handle, (const char *)value_name, value);
    if (err != ESP_OK)
        return err;

    // Commit
    err = nvs_commit(my_handle);
    if (err != ESP_OK)
        return err;

    // Close
    nvs_close(my_handle);
    return ESP_OK;
}

/* Read from NVS */
esp_err_t read_from_nvs(uint8_t *card, char *card_name, int8_t *status, char *status_name)
{
    nvs_handle_t my_handle;
    esp_err_t err;

    // Open
    err = nvs_open(STORAGE_NAMESPACE, NVS_READWRITE, &my_handle);
    if (err != ESP_OK)
        return err;

    // Read
    err = nvs_get_blob(my_handle, card_name, card, &card_size);
    if (err != ESP_OK)
        return err;
    err = nvs_get_i8(my_handle, status_name, status);
    if (err != ESP_OK)
        return err;

    // Close
    nvs_close(my_handle);
    return ESP_OK;
}

/* Read from NVS */
esp_err_t read_from_nvs_single(int16_t *value, char *value_name)
{
    nvs_handle_t my_handle;
    esp_err_t err;

    // Open
    err = nvs_open(STORAGE_NAMESPACE, NVS_READWRITE, &my_handle);
    if (err != ESP_OK)
        return err;

    // Read
    err = nvs_get_i16(my_handle, value_name, value);
    if (err != ESP_OK)
        return err;

    // Close
    nvs_close(my_handle);
    return ESP_OK;
}

void nvs_init(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);
}
// ============================ Login =================================
/* Write login data to NVS */
esp_err_t write_login_data_to_nvs(uint8_t *login_card, int8_t login_status)
{
    return write_to_nvs(login_card, "login_card", login_status, "login_status");
}

/* Read login_data from NVS */
esp_err_t read_login_data_from_nvs(uint8_t *login_card, int8_t *login_status)
{
    return read_from_nvs(login_card, "login_card", login_status, "login_status");
}

// ============================ Process =================================
/* Write login data to NVS */
esp_err_t write_process_data_to_nvs(uint8_t *process_card, int8_t process_status)
{
    return write_to_nvs(process_card, "process_card", process_status, "process_status");
}

/* Read login_data from NVS */
esp_err_t read_process_data_from_nvs(uint8_t *process_card, int8_t *process_status)
{
    return read_from_nvs(process_card, "process_card", process_status, "process_status");
}

// ============================ Counter =================================
/* Write counter value to NVS */
esp_err_t write_counter_value_to_nvs(int16_t counter)
{
    return write_to_nvs_single(counter, "counter");
}

/* Read counter value from NVS */
esp_err_t read_counter_value_from_nvs(int16_t *counter)
{
    return read_from_nvs_single(counter, "counter");
}

// ============================ isProgrammerStatus =================================
/* Writeprogrammer status to NVS */
esp_err_t write_programmer_status_to_nvs(int16_t status)
{
    return write_to_nvs_single(status, "Programmer");
}

/* Read programmer status from NVS */
esp_err_t read_programmer_status_from_nvs(int16_t *status)
{
    return read_from_nvs_single(status, "Programmer");
}
