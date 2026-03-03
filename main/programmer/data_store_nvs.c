#include "data_store_nvs.h"
#include "esp_system.h"
#include "nvs.h"
#include "nvs_flash.h"
#include <esp_log.h>

#include <string.h>


bool eeprom_read(const char *namespace_name, char *key, void *value, eNvsParamType_t type)
{

    esp_err_t err;
    nvs_handle_t myHandle;

    err = nvs_open(namespace_name, NVS_READWRITE, &myHandle);

    if (err != ESP_OK)
    {
        return false;
    }
    else
    {
        // Handle successful NVS open
    }

    size_t requiredSize;
    switch (type)
    {
        case NVS_U8:
            {
                // uint8_t valWrite = *((uint8_t *)value);
                err = nvs_get_u8(myHandle, key, (uint8_t *)value);
                // if (!nvsSlotExist(err))
                //     err = nvs_set_u8(myHandle, key, valWrite);
                break;
            }
        case NVS_U16:
            {
                // uint16_t valWrite = *((uint16_t *)value);
                err = nvs_get_u16(myHandle, key, (uint16_t *)value);
                // if (!nvsSlotExist(err))
                //     err = nvs_set_u16(myHandle, key, valWrite);
                break;
            }
        case NVS_U32:
            {
                // uint32_t valWrite = *((uint32_t *)value);
                err = nvs_get_u32(myHandle, key, (uint32_t *)value);
                // if (!nvsSlotExist(err))
                //     err = nvs_set_u32(myHandle, key, valWrite);
                break;
            }
        case NVS_STR:
            {
                err = nvs_get_str(myHandle, key, NULL, &requiredSize);
                // if (nvsSlotExist(err))
                err = nvs_get_str(myHandle, key, (char *)value, &requiredSize);
                // else
                //     err = nvs_set_str(myHandle, key, (const char *)value);
                break;
            }
        default:
            break;
    }

    nvs_commit(myHandle);
    nvs_close(myHandle);

    return (err == ESP_OK ? true : false);
}

/**
 * @brief Read data from the Non-Volatile Storage (NVS).
 *
 * This function reads data from the NVS in the specified namespace. It supports
 * reading different data types such as strings, uint8_t, uint16_t, and
 * uint32_t. The data is retrieved based on the keys provided in an array of
 * `eeprom_key_value_t` structures.
 *
 * @param namespace_name The NVS namespace from which to read data.
 * @param key_values A pointer to an array of `eeprom_key_value_t` structures
 * containing the keys from which to read and store the data.
 * @param num_key_values The number of key-value pairs to read from NVS.
 * @return esp_err_t An `esp_err_t` value indicating the success or failure of
 * the read operation.
 *   - ESP_OK: Read operation completed successfully.
 *   - Other error codes if there was an issue with the read operation.
 */
bool eeprom_write(const char *namespace_name, char *key, void *value, eNvsParamType_t type)
{
    esp_err_t err;
    nvs_handle_t myHandle;

    err = nvs_open(namespace_name, NVS_READWRITE, &myHandle);

    if (err != ESP_OK)
    {
        return false;
    }
    else
    {
        // Handle successful NVS open
    }

    switch (type)
    {
        case NVS_U8:
            {
                uint8_t valWrite = *((uint8_t *)value);
                err              = nvs_set_u8(myHandle, key, valWrite);
                break;
            }
        case NVS_U16:
            {
                uint16_t valWrite = *((uint16_t *)value);
                err               = nvs_set_u16(myHandle, key, valWrite);
                break;
            }
        case NVS_U32:
            {
                uint32_t valWrite = *((uint32_t *)value);
                err               = nvs_set_u32(myHandle, key, valWrite);
                break;
            }
        case NVS_STR:
            {
                err = nvs_set_str(myHandle, key, (const char *)value);
                break;
            }
        default:
            break;
    }

    nvs_commit(myHandle);
    nvs_close(myHandle);

    return (err == ESP_OK ? true : false);
}
void NVS_init()
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
}