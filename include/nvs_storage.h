#ifndef NVS_STORAGE_H_
#define NVS_STORAGE_H_

#include "main.h"

void nvs_init(void);

// Login
esp_err_t write_login_data_to_nvs(uint8_t *login_card, int8_t login_status);
esp_err_t read_login_data_from_nvs(uint8_t *login_card, int8_t *login_status);

// Process
esp_err_t write_process_data_to_nvs(uint8_t *login_card, int8_t login_status);
esp_err_t read_process_data_from_nvs(uint8_t *login_card, int8_t *login_status);

// Counter
esp_err_t write_counter_value_to_nvs(int16_t counter);
esp_err_t read_counter_value_from_nvs(int16_t *counter);

// isProgrammerStatus
esp_err_t write_programmer_status_to_nvs(int16_t status);
esp_err_t read_programmer_status_from_nvs(int16_t *status);

#endif  //NVS_STORAGE_H_