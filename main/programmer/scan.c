
/* Scan Example

   This example code is in the Public Domain (or CC0 licensed, at your option.)

   Unless required by applicable law or agreed to in writing, this
   software is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR
   CONDITIONS OF ANY KIND, either express or implied.
*/

/*
    This example shows how to scan for available set of APs.
*/
#include "scan.h"
#include "cJSON.h"
#include "esp_log.h"
#include "esp_wifi.h"
#include <semaphore_mutex.h>
#include <stdbool.h>
#include <string.h>
#define DEFAULT_SCAN_LIST_SIZE 10

static const char *TAG = "scan";

wifi_ap_record_t ap_info[DEFAULT_SCAN_LIST_SIZE];
uint16_t ap_count = 0;
cJSON *scan_info;  // create empty JSON packet
char *scan_list = NULL;
static void CreateScanJsonPacket()
{
    scan_info         = cJSON_CreateObject();  // create empty JSON packet
    cJSON *ssid       = NULL;
    cJSON *rssi       = NULL;
    cJSON *json_array = cJSON_CreateArray();
    cJSON_AddItemToObject(scan_info, "scan", json_array);  // link empty array with json packet

    for (int i = 0; (i < DEFAULT_SCAN_LIST_SIZE) && (i < ap_count); i++)
    {
        cJSON *json_array_object = cJSON_CreateObject();
        cJSON_AddItemToArray(json_array, json_array_object);  // put above two objects in an array
        ssid = cJSON_CreateString((char *)ap_info[i].ssid);
        rssi = cJSON_CreateNumber(ap_info[i].rssi);
        cJSON_AddItemToObject(json_array_object, "ssid", ssid);  // link empty array with json packet
        cJSON_AddItemToObject(json_array_object, "rssi", rssi);  // link empty array with json packet
    }
    scan_list = cJSON_Print(scan_info);
    ESP_LOGE("str", " %s", scan_list);
}

void wifi_scan()
{
    wifi_mode_t mode;
    uint16_t number;
    esp_err_t err = esp_wifi_get_mode(&mode);
    if (err == ESP_OK)
    {
        switch (mode)
        {
            case WIFI_MODE_AP:
                ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_APSTA));
                esp_wifi_disconnect();  // call it otherwise scan does not work
                // vTaskDelay(pdMS_TO_TICKS(1000));
                number = DEFAULT_SCAN_LIST_SIZE;
                memset(ap_info, 0, sizeof(ap_info));
                esp_wifi_scan_start(NULL, true);
                // vTaskDelay(1200);
                ESP_ERROR_CHECK(esp_wifi_scan_get_ap_records(&number, ap_info));
                ESP_ERROR_CHECK(esp_wifi_scan_get_ap_num(&ap_count));
                ESP_LOGE(TAG, "Total APs scanned = %u", ap_count);
                CreateScanJsonPacket();
                ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
                break;
                ;
            default:
                esp_wifi_disconnect();  // call it otherwise scan does not work
                number = DEFAULT_SCAN_LIST_SIZE;
                memset(ap_info, 0, sizeof(ap_info));
                esp_wifi_scan_start(NULL, true);
                ESP_ERROR_CHECK(esp_wifi_scan_get_ap_records(&number, ap_info));
                ESP_ERROR_CHECK(esp_wifi_scan_get_ap_num(&ap_count));
                ESP_LOGE(TAG, "Total APs scanned = %u", ap_count);
                CreateScanJsonPacket();
        }
    }
    else
    {
        printf("Failed to get Wi-Fi mode\n");
    }
}
