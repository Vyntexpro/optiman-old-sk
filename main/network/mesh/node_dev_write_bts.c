#include "mesh/node_dev_write_bts.h"

static const char *TAG = "Node:";
cJSON *json_root       = NULL;
char temp_arr[20]      = {0x00};

void get_wifi_mac(void);
char *card2string(uint8_t mac[]);
char *mac2string(uint8_t mac[]);

/**
 * @brief Payload depends on which API being called,
 * @param data payload buffer from node to master device
 *
 */
void make_http_payload(
    api_t api,
    char *json_data)  // server v1.3 done // TODO in sparetime -use *json_data
                      // instead of node_write.http_req_payload
{
    json_root = cJSON_CreateObject();

    switch (api)
    {
        case kSessionToken:
            ESP_LOGD(TAG, "kSessionToken");
            get_wifi_mac();
            cJSON_AddNumberToObject(json_root, "api", api);
            cJSON_AddStringToObject(json_root, "username",
                                    mac2string(device_data.deviceUId));
            cJSON_AddStringToObject(json_root, "password", "epteck@12345");
            break;

        case kScanCard:  // complete
            ESP_LOGD(TAG, "kScanCard");
            cJSON_AddNumberToObject(json_root, "api", api);
            cJSON_AddStringToObject(json_root, "deviceUId",
                                    mac2string(device_data.deviceUId));
            cJSON_AddStringToObject(json_root, "scanCardUId",
                                    card2string(device_data.card_data.currScannedCard));
            cJSON_AddBoolToObject(json_root, "isOnline", device_data.is_Online);
            if (!device_data.is_Online)
            {
                cJSON_AddNumberToObject(json_root, "createdAt", device_data.unix_history_time);
            }
            else
            {
                //! No Need of the time in case of the online request
                // cJSON_AddNumberToObject(json_root, "createdAt", device_data.unix_time);
            }
            if (device_data.login_status == LOGOUT_STATUS)
            {
                cJSON_AddStringToObject(json_root, "loginCardUId", "");
            }
            else
            {
                cJSON_AddStringToObject(json_root, "loginCardUId",
                                        card2string(device_data.card_data.currLoginCard));
            }

            if (device_data.process_status == NO_PROCESS)
            {
                cJSON_AddStringToObject(json_root, "processCardUId", "");
            }
            else
            {
                cJSON_AddStringToObject(
                    json_root, "processCardUId",
                    card2string(device_data.card_data.currProcessCard));
            }

            // if (device_data.login_status == LOGOUT_STATUS ||
            // device_data.process_status == NO_PROCESS)
            // {
            //     cJSON_AddStringToObject(json_root, "loginCardUId", "");
            //     cJSON_AddStringToObject(json_root, "processCardUId", "");
            // }
            // else
            // {
            //     cJSON_AddStringToObject(json_root, "loginCardUId",
            //     card2string(device_data.card_data.currLoginCard));
            //     cJSON_AddStringToObject(json_root, "processCardUId",
            //     card2string(device_data.card_data.currProcessCard));
            // }
            break;

        case kProcessCardOut:
            ESP_LOGD(TAG, "kProcessCardOut");
            cJSON_AddNumberToObject(json_root, "api", api);
            cJSON_AddStringToObject(json_root, "deviceUId",
                                    mac2string(device_data.deviceUId));
            cJSON_AddStringToObject(json_root, "scanCardUId",
                                    card2string(device_data.card_data.currProcessCard));
            cJSON_AddStringToObject(json_root, "loginCardUId", "");
            cJSON_AddStringToObject(json_root, "processCardUId", "");
            break;

        case kLoginCardOut:
            ESP_LOGD(TAG, "kLoginCardOut");
            cJSON_AddNumberToObject(json_root, "api", api);
            cJSON_AddStringToObject(json_root, "deviceUId",
                                    mac2string(device_data.deviceUId));
            cJSON_AddStringToObject(json_root, "scanCardUId",
                                    card2string(device_data.card_data.currLoginCard));
            cJSON_AddStringToObject(json_root, "loginCardUId", "");
            cJSON_AddStringToObject(json_root, "processCardUId", "");
            break;

        case kHeartbeat:
            ESP_LOGD(TAG, "kHeartbeat");
            break;
        case KGetServerStatus:
            ESP_LOGD(TAG, "KGetServerStatus");
            break;

        case kGetLastLoginRecord:
            ESP_LOGD(TAG, "kGetLastLoginRecord");
            break;

        case kGetRGBLedParamter:
            ESP_LOGD(TAG, "kGetRGBLedParamter");
            break;

        case kGetBuzzerParamter:
            ESP_LOGD(TAG, "kGetBuzzerParamter");
            break;

        case kGetOrderNoOperationIdByDeviceId:
            ESP_LOGD(TAG, "kGetOrderNoOperationIdByDeviceId");
            break;
        case kSetRGBLedParameterFlag:
            ESP_LOGD(TAG, "kSetRGBLedParameterFlag");
            break;

        case kSetBuzzerParamterFlag:
            ESP_LOGD(TAG, "kSetBuzzerParamterFlag");
            break;

        case KSendEnergyParameter:
            ESP_LOGD(TAG, "KSendEnergyParameter");
            cJSON_AddNumberToObject(json_root, "api", api);
            cJSON_AddStringToObject(json_root, "deviceUId",
                                    mac2string(device_data.deviceUId));
            cJSON_AddNumberToObject(json_root, "needleTime", device_data.energy_parameter.active_needle_time);
            // cJSON_AddNumberToObject(json_root, "needleTime", device_data.energy_parameter.current_needle_time);
            cJSON_AddNumberToObject(json_root, "voltage", device_data.energy_parameter.volts);
            cJSON_AddNumberToObject(json_root, "current", device_data.energy_parameter.average_current);
            cJSON_AddNumberToObject(json_root, "power", device_data.energy_parameter.average_power);
            if (device_data.login_status == LOGIN_STATUS)
            {
                cJSON_AddStringToObject(json_root, "loginCardUId",
                                        card2string(device_data.card_data.currLoginCard));
            }
            else
            {
                cJSON_AddStringToObject(json_root, "loginCardUId", "");
            }
            break;

        default:
            break;
    }

    node_write.http_req_payload = cJSON_Print(json_root);
    cJSON_Minify(node_write.http_req_payload);
    ESP_LOGD(TAG, "%s", node_write.http_req_payload);

    cJSON_Delete(json_root);
}

/**
 * @brief Decides what API should be called based on 'cardId', and some login
 * and operation flags
 * @param cardId card ID of scanned card
 */
api_t decide_api_to_call(uint8_t cardId[])
{
    memcpy(device_data.card_data.currScannedCard, cardId, CARD_ID_SIZE);

    if (memcmp(device_data.card_data.currScannedCard,
               device_data.card_data.currLoginCard, CARD_ID_SIZE) == 0)  // logout
    {
        return kLoginCardOut;
    }
    else
    {
        return kScanCard;  // backend handle all 3 cases (login, unit/bundle, process =card )
    }
}

void get_wifi_mac(void)
{
    static bool is_mac_received = false;
    if (is_mac_received)
        return;

    if (esp_wifi_get_mac(ESP_IF_WIFI_STA, device_data.deviceUId) == ESP_OK)
        is_mac_received = true;
}

char *mac2string(uint8_t mac[])
{
    sprintf(temp_arr, "" MACSTR "", MAC2STR(mac));
    return temp_arr;
}

char *card2string(uint8_t cardId[])
{
    sprintf(temp_arr, "" CARDSTR "", CARD2STR(cardId));
    return temp_arr;
}
