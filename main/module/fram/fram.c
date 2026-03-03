#include <stdint.h>

#include "fram/fram_bts.h"
#include "main.h"
#include "fram/fram.h"
#include <stdio.h>
#include "stdlib.h"
#include "string.h"
#include "esp_log.h"
#include "esp_err.h"
#define VOID_SATE (0x00)
static const char *TAG = "FRAM";
//CRC check values
const uint32_t CRC_NUMBER = 0x11223344;
//* Addressess
#define MAX_RETRIES 2
const uint16_t CRC_ADDR               = 0x0000;  // CRC ADRESS 15 byte
const uint16_t SERVER_IP_ADDR         = 0x000F;  // SERVER IP ADDRESS 32 B
const uint16_t WIF_SSID_ADDR          = 0x0023;  // WIFI SSID ADDRESS 32B
const uint16_t WIFI_PASSWORD_ADDR     = 0x0046;  // WIFI PASSWORD ADDRESS 32 B
const uint16_t FIRMWARE_VERSION_ADDR  = 0x0069;  // FIRMWARE VERSION ADDRESS 10 B
const uint16_t READ_PTR_ADDR          = 0x007D;  // Read Pointer Address 5B
const uint16_t WRITE_PTR_ADDR         = 0x0082;  // Read Pointer Address 5B
const uint16_t EVENT_COUNT_ADD        = 0x0087;  // Write Pointer Address 12B
const uint16_t LOGIN_CARD_UID_ADD     = 0x0093;  // LOGIN CARD UID
const uint16_t LOGIN_CARD_STATUS      = 0x009D;  // LOGIN CARD STATUS
const uint16_t LOGIN_USER_ID          = 0x00A7;  // LOGIN USER UID
const uint16_t ENERGY_ADDRESS         = 0x00B4;  // PF Counter
const uint16_t NEEDLE_TIME_ADDRESS    = 0x00C8;  // Needle Time
const uint16_t SAVING_CREDENTIAL_FLAG = 0x00DB;  // PF Counter
// 🔹 New CR-Card entries start here
const uint16_t CR_CARD_UID_ADD = 0x00DC;  // CR-Card UID (10B)
const uint16_t CR_CARD_STATUS  = 0x00E6;  // CR-Card STATUS (1B)
const uint16_t SIZE_OF_FRAM    = 0x1000;  //size of FRAM


void url_decode(char *decoded, const char *encoded, int max_length)
{
    char hex[3] = {0};
    int i, j = 0;
    for (i = 0; encoded[i] != '\0' && j < max_length - 1; i++)
    {
        if (encoded[i] == '%' && encoded[i + 1] && encoded[i + 2])
        {
            hex[0]       = encoded[i + 1];
            hex[1]       = encoded[i + 2];
            decoded[j++] = (char)strtol(hex, NULL, 16);
            i += 2;
        }
        else
        {
            decoded[j++] = encoded[i];
        }
    }
    decoded[j] = '\0';  // Null-terminate the decoded string
}


void PerformNvsFramParameter(bool read_write)
{
    if (read_write)
    {
        //fram_write(&EVENT_COUNT_ADD, (uint8_t *)&fram_config.pending_event, 2);
        // fram_write(&WRITE_PTR_ADDR, (uint8_t *)&fram_config.write_pointer, 2);
        // fram_write(&READ_PTR_ADDR, (uint8_t *)&fram_config.read_pointer, 2);
        esp_err_t ret;
        ret = fram_write(&WRITE_PTR_ADDR, (uint8_t *)&fram_config.write_pointer, 2);
        if (ret != ESP_OK)
        {
            ESP_LOGE(TAG, "EEPROM Write Failed at WRITE_PTR_ADDR: %s", esp_err_to_name(ret));
        }
        else
        {
            ESP_LOGI(TAG, "EEPROM Write Success at WRITE_PTR_ADDR");
        }

        esp_err_t ret1;
        ret1 = fram_write(&EVENT_COUNT_ADD, (uint8_t *)&fram_config.pending_event, 2);
        if (ret1 != ESP_OK)
        {
            ESP_LOGE(TAG, "EEPROM Write Failed at EVENT_COUNT_ADD: %s", esp_err_to_name(ret1));
        }
        else
        {
            ESP_LOGI(TAG, "EEPROM Write Success at EVENT_COUNT_ADD");
        }

        esp_err_t ret2;
        ret2 = fram_write(&READ_PTR_ADDR, (uint8_t *)&fram_config.read_pointer, 2);
        if (ret2 != ESP_OK)
        {
            ESP_LOGE(TAG, "EEPROM Write Failed at READ_PTR_ADDR: %s", esp_err_to_name(ret2));
        }
        else
        {
            ESP_LOGI(TAG, "EEPROM Write Success at READ_PTR_ADDR");
        }
    }
    else
    {
        fram_read(&EVENT_COUNT_ADD, (uint8_t *)&fram_config.pending_event, 2);
        fram_read(&WRITE_PTR_ADDR, (uint8_t *)&fram_config.write_pointer, 2);
        fram_read(&READ_PTR_ADDR, (uint8_t *)&fram_config.read_pointer, 2);
        ESP_LOGI("FRAM", "read_pointer: %d", fram_config.read_pointer);
        ESP_LOGI("FRAM", "pending_event: %d", fram_config.pending_event);
        ESP_LOGI("FRAM", "write_pointer: %d", fram_config.write_pointer);
    }
}
void convertUint64ToBytes(uint64_t value, uint8_t *bytes)
{
    for (int i = 0; i < 8; ++i)
    {
        bytes[i] = (value >> (8 * (7 - i))) & 0xFF;
    }
}
void SaveHistoryDataToFram(uint8_t *event_data, uint64_t *time_stamp)
{
    ESP_LOGI(TAG, "saving start at %d", fram_config.pending_event);
    ESP_LOGI("FRAM_BTS", "read_pointer: %d", fram_config.read_pointer);
    ESP_LOGI("FRAM_BTS", "write_pointer: %d", fram_config.write_pointer);

    if (fram_config.write_pointer < OFFLINE_HISTORY_SIZE)
    {
        // Calculate the address for writing into FRAM
        uint16_t addr = fram_config.write_pointer * sizeof(uint8_t) * 13 + 400;
        ESP_LOGI(TAG, "Saving at  %d", addr);
        // Convert uint64_t timestamp into an array of 8 bytes (little-endian)
        uint8_t time[8] = {VOID_SATE};  // uint8_t Array of length 8 use to store uint64_t timestamp
        convertUint64ToBytes(*time_stamp, time);

        // Write event_data (5 bytes) into FRAM
        fram_write(&addr, event_data, sizeof(uint8_t) * 5);
        addr += 5;
        // Write timestamp (8 bytes) into FRAM
        fram_write(&addr, time, sizeof(uint8_t) * 8);

        fram_config.write_pointer++;
        fram_config.pending_event++;
        ESP_LOGW(TAG, "Pending Event %d", fram_config.pending_event);
        PerformNvsFramParameter(true);
    }
    else
    {
        //CXX Compiler
        ESP_LOGW(TAG, "Data not saved for the event %d", fram_config.pending_event);
            device_data.lcd_msg_flag = MSG_MEMORY_FULL;
            device_data.rgb_led_flag = ERROR_SCAN_FLAG;
            xTaskNotifyGive(xBuzzerTask);
    }
}
/**
 * @brief 
 * 
 * @param loginUID 
 */
void SaveLoginCardUID(uint8_t *loginUID)
{
    fram_write(&LOGIN_CARD_UID_ADD, (uint8_t *)loginUID, sizeof(uint8_t) * 5);
}
/**
 * @brief 
 * 
 * @param loginUID 
 */
void GetLoginCardUID(uint8_t *loginUID)
{
    fram_read(&LOGIN_CARD_UID_ADD, (uint8_t *)loginUID, sizeof(uint8_t) * 5);
}
/**
 * @brief Save CR-Card UID (5 bytes) into FRAM
 * 
 * @param crUID pointer to 5-byte array
 */
void SaveCRCardUID(uint8_t *crUID)
{
    fram_write(&CR_CARD_UID_ADD, (uint8_t *)crUID, sizeof(uint8_t) * 5);
}

/**
 * @brief Get CR-Card UID (5 bytes) from FRAM
 * 
 * @param crUID pointer to 5-byte array
 */
void GetCRCardUID(uint8_t *crUID)
{
    fram_read(&CR_CARD_UID_ADD, (uint8_t *)crUID, sizeof(uint8_t) * 5);
}

void SaveLoginStatus(uint8_t *status)
{
    fram_write(&LOGIN_CARD_STATUS, (uint8_t *)status, sizeof(uint8_t) * 1);
}

void GetLoginStatus(uint8_t *status)
{
    fram_read(&LOGIN_CARD_STATUS, (uint8_t *)status, sizeof(uint8_t) * 1);
}
void SaveLoginUserID(uint8_t *userID)
{
    fram_write(&LOGIN_CARD_STATUS, (uint8_t *)userID, sizeof(uint8_t) * 4);
}

void GetLoginUserID(uint8_t *userID)
{
    fram_read(&LOGIN_CARD_STATUS, (uint8_t *)userID, sizeof(uint8_t) * 4);
}
uint64_t convertBytesToUint64(uint8_t *bytes)
{
    uint64_t result = 0;

    // Iterate over each byte and construct the uint64_t value
    for (int i = 0; i < 8; ++i)
    {
        result |= ((uint64_t)bytes[i] << (8 * (7 - i)));
    }

    return result;
}
/**
 * @brief
 *
 * @param event_data
 */
void RetriveHistoryDataFromFram(uint8_t *event_data, uint64_t *timestamp)
{
    uint16_t addr = fram_config.read_pointer * sizeof(uint8_t) * 13 + 400;
    ESP_LOGI(TAG, "Start Reading");
    // Read event_data (5 bytes)
    fram_read(&addr, event_data, sizeof(uint8_t) * 5);

    // Read timestamp (8 bytes) and convert it to uint64_t
    uint8_t time[8] = {0};
    addr += 5;
    fram_read(&addr, time, sizeof(uint8_t) * 8);
    *timestamp = convertBytesToUint64(time);

    fram_config.read_pointer++;

    if (fram_config.pending_event > 0)
    {
        fram_config.pending_event--;
    }
    else
    {
        ESP_LOGE("FRAM", "pending_event already zero!");
    }

    ESP_LOGI("FRAM_BTS", "read_pointer: %d", fram_config.read_pointer);
    ESP_LOGI("FRAM_BTS", "pending_event: %d", fram_config.pending_event);
    ESP_LOGI("FRAM_BTS", "write_pointer: %d", fram_config.write_pointer);
    // Perform error checks here if required
    // ...

    // Reset pointers and pending events if necessary
    if (fram_config.read_pointer == fram_config.write_pointer)
    {
        fram_config.read_pointer  = 0;
        fram_config.write_pointer = 0;
        fram_config.pending_event = 0;
        ESP_LOGI("FRAM_BTS", "read_pointer: %d", fram_config.read_pointer);
        ESP_LOGI("FRAM_BTS", "pending_event: %d", fram_config.pending_event);
        ESP_LOGI("FRAM_BTS", "write_pointer: %d", fram_config.write_pointer);
    }

    PerformNvsFramParameter(true);
}
void SetFirmwareVersion(char *firmwareversion)
{
    fram_write(&FIRMWARE_VERSION_ADDR, (uint8_t *)firmwareversion, 10);
}
void GetFirmwareVersion(char *firmwareversion)
{
    char dummy[32] = {0x00};
    fram_read(&FIRMWARE_VERSION_ADDR, (uint8_t *)dummy, 10);
    snprintf(firmwareversion, "%s", (char *)dummy, 10);
    printf("firmwareversion %s\n", firmwareversion);
}
void SetIpAddress(char *ip)
{
    fram_write(&SERVER_IP_ADDR, (uint8_t *)ip, 20);
}
void GetIpAddress(char *ip)
{
    fram_read(&SERVER_IP_ADDR, (uint8_t *)ip, 20);
    //  strncpy(ip, "192.168.0.101", 20);
}
void SetWifiCredential(char *ssid, char *password)
{

    fram_write(&WIF_SSID_ADDR, (uint8_t *)ssid, 32);
    fram_write(&WIFI_PASSWORD_ADDR, (uint8_t *)password, 32);
}
void GetWifiCredential(char *ssid, char *password)
{
    // char dummy[32 + 1] = {0};                         // Initialize dummy array with 0
    // fram_read(&WIF_SSID_ADDR, (uint8_t *)dummy, 32);  // Read SSID from FRAM
    // strncpy(ssid, dummy, 32);
    // // strncpy(ssid, "CARE", 32);                      // Copy at most 32 characters from dummy to ssid

    // memset(dummy, 0, 32);                                  // Clear dummy array
    // fram_read(&WIFI_PASSWORD_ADDR, (uint8_t *)dummy, 32);  // Read password from FRAM
    // strncpy(password, dummy, 32);
    // // strncpy(password, "Emshafique", 32);                          // Copy at most 32 characters from dummy to password
    // ESP_LOGI(TAG, "SSID: %s\n", ssid);                     // Print SSID
    // ESP_LOGI(TAG, "Password: %s\n", password);             // Print password
    char encoded_ssid[33]     = {0};
    char encoded_password[65] = {0};  // Increased size for longer passwords

    fram_read(&WIF_SSID_ADDR, (uint8_t *)encoded_ssid, 32);
    fram_read(&WIFI_PASSWORD_ADDR, (uint8_t *)encoded_password, 64);

    // Decode SSID and Password before returning
    url_decode(ssid, encoded_ssid, 32);
    url_decode(password, encoded_password, 64);

    ESP_LOGI(TAG, "Decoded SSID: %s", ssid);
    ESP_LOGI(TAG, "Decoded Password: %s", password);
}
bool CheckCRC(void)
{
    esp_err_t ret;
    uint32_t storedCRC = VOID_SATE;
    int retry_count    = 0;

    // Retry reading the stored CRC value from FRAM
    do
    {
        ret = fram_read(&CRC_ADDR, (uint8_t *)&storedCRC, sizeof(uint32_t));
        if (ret == ESP_OK)
        {
            break;
        }
        retry_count++;
        ESP_LOGW(TAG, "Read Attempt %d Failed: %s", retry_count, esp_err_to_name(ret));
    } while (ret != ESP_OK && retry_count < MAX_RETRIES);

    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "First Read Attempt Failed after %d retries", retry_count);
        return false;
    }
    // Compare the stored CRC with the expected CRC
    if (storedCRC != CRC_NUMBER)
    {
        // Write the expected CRC to FRAM
        retry_count = 0;
        do
        {
            ret = fram_write(&CRC_ADDR, (uint8_t *)&CRC_NUMBER, sizeof(uint32_t));
            if (ret == ESP_OK)
            {
                break;
            }
            retry_count++;
            ESP_LOGW(TAG, "Write Attempt %d Failed: %s", retry_count, esp_err_to_name(ret));
        } while (ret != ESP_OK && retry_count < MAX_RETRIES);
        if (ret != ESP_OK)
        {
            ESP_LOGE(TAG, "Write Attempt Failed after %d retries", retry_count);
            return false;
        }
        // Verify the written CRC value
        storedCRC   = VOID_SATE;
        retry_count = 0;
        do
        {
            ret = fram_read(&CRC_ADDR, (uint8_t *)&storedCRC, sizeof(uint32_t));
            if (ret == ESP_OK)
            {
                break;
            }
            retry_count++;
            ESP_LOGW(TAG, "Verification Read Attempt %d Failed: %s", retry_count, esp_err_to_name(ret));
        } while (ret != ESP_OK && retry_count < MAX_RETRIES);
        if (ret != ESP_OK || storedCRC != CRC_NUMBER)
        {
            ESP_LOGE(TAG, "Third Read Attempt Failed or CRC mismatch after %d retries", retry_count);
            return false;
        }
    }
    // Return true to indicate successful CRC check
    return true;
}
void floatToByteArray(float floatValue, uint8_t byteArray[])
{
    uint8_t *floatPointer = (uint8_t *)&floatValue;
    for (int i = 0; i < 4; i++)
    {
        byteArray[i] = floatPointer[i];
    }
}

float byteArrayToFloat(uint8_t byteArray[])
{
    float floatValue;
    uint8_t *floatPointer = (uint8_t *)&floatValue;
    for (int i = 0; i < 4; i++)
    {
        floatPointer[i] = byteArray[i];
    }
    return floatValue;
}
void SaveEnergyValue(float *energy)
{
    uint8_t byteArray[4];
    floatToByteArray(*energy, byteArray);
    fram_write(&ENERGY_ADDRESS, (uint8_t *)byteArray, 4);
}
void GetEnergyValue(float *energy)
{
    uint8_t byteArray[4];
    fram_read(&ENERGY_ADDRESS, (uint8_t *)byteArray, 4);
    *energy = byteArrayToFloat(byteArray);
}
void SaveNeedleTime(float *needleTime)
{
    uint8_t byteArray[4];
    floatToByteArray(*needleTime, byteArray);
    fram_write(&NEEDLE_TIME_ADDRESS, (uint8_t *)byteArray, 4);
}
void GetNeedleTime(float *needleTime)
{
    uint8_t byteArray[4];
    fram_read(&NEEDLE_TIME_ADDRESS, (uint8_t *)byteArray, 4);
    *needleTime = byteArrayToFloat(byteArray);
}
void CredentialFlag(uint8_t *flag, bool value)
{
    if (value == true)
    {
        fram_write(&SAVING_CREDENTIAL_FLAG, flag, 1);
    }
    if (value == false)
    {
        fram_read(&SAVING_CREDENTIAL_FLAG, flag, 1);
        printf("flag is false %d\n", *flag);
    }
}