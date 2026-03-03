#include <time.h>      // struct tm, time_t, mktime, strptime
#include <sys/time.h>  // settimeofday, struct timeval
#include <stdlib.h>    // setenv
#include <string.h>    // memset, strncpy
#include <stdio.h>     // sscanf


#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>
#include "esp_sntp.h"
#include "time.h"

#include "mesh/node_dev_read_bts.h"
#include "rtc/rtc.h"
#include "fram/fram.h"
#include "mesh/node_dev_write.h"
#include "rgb_led/rgb_led.h"
#include "buzzer/buzzer.h"
#include "nvs_storage.h"
#include "semaphore_mutex.h"
#include "main.h"
static const char *TAG = "Node:";

#define LOGINCARD   "LOGINCARD"
#define PROCESSCARD "PROCESSCARD"
#define UNITCARD    "UNITCARD"
#define UNKNOWNCARD "Unknown Card"

node_read_json_data_t json_payload;
uint8_t deviceDashBoardControlStatus_int      = 0;
uint8_t deviceDashBoardControlStatus_int_prev = 0;
bool is_first_time_rgb_parameter_get          = false;
bool is_first_time_buzzer_parameter_get       = false;
/**
 * @brief Fetch Buzzer Parameters from the server 
 * 
 */
void extract_buzzer_parameters();
/**
 * @brief Fetch scan card information  
 * 
 * @return true 
 * @return false 
 */
bool scan_card_api_func();
/**
 * @brief Set Current login card to logout card
 * 
 * @return true 
 * @return false 
 */
bool logout_card_api_function();
/**
 * @brief set current process card to process card out  
 * 
 * @return true 
 * @return false 
 */
bool process_card_out_api_func();
/**
 * @brief Get the apiId object
 * 
 * @return api_t 
 */
api_t get_apiId();
/**
 * @brief Get the response object
 * 
 * @return int16_t 
 */
int16_t get_response();
/**
 * @brief Set current login card value to zero and set flag of logout card
 * 
 * @return true 
 * @return false 
 */
bool logout_card_detected();
/**
 * @brief Set current process card value to zero and set flag of process card out
 * 
 * @return true 
 * @return false 
 */
bool process_out_card_detected();

/**
 * @brief Extract scan card UID from the JSON packet
 * 
 * @return true 
 * @return false 
 */
bool extract_scan_cardId();
/**
 * @brief Get the card type object
 * 
 * @return true 
 * @return false 
 */
bool get_card_type();
/**
 * @brief Get Login card type
 * 
 * @return true 
 * @return false 
 */
bool retrieve_login_cardId();
/**
 * @brief Get Process card ID
 * 
 * @return true 
 * @return false 
 */
bool retrieve_process_cardId();
/**
 * @brief Get Unit Card ID
 * 
 * @return true 
 * @return false 
 */
bool retrieve_unit_cardId();
/**
 * @brief Get Access Token 
 * 
 * @return true 
 * @return false 
 */
bool retrieve_access_token();
/**
 * @brief Remove Doule Quotes from the string  //! Not Used 
 * @param self 
 * @return true 
 * @return false 
 */
bool remove_double_quotes(char *self);
/**
 * @brief Get the Oredr Oper Id object
 * 
 * @return true 
 * @return false 
 */
bool getOredrOperId();
/**
 * @brief Extract RGB values of different status from the backend
 * 
 */
void extract_rgb_values();
/**
 * @brief Get paramters from the heartbeat response
 * 
 * @return true 
 * @return false 
 */
bool heartbeat_response_check();
/**
 * @brief Set the default value of json data object
 * 
 * @param data 
 * @return true 
 * @return false 
 */
bool set_default_value_of_json_data(node_read_json_data_t *data);
/**
 * @brief Get the server status object
 * 
 */
void get_server_status();
/**
 * @brief Parse Boolean variable value
 * 
 * @param node 
 * @param booleanValue 
 * @return true 
 * @return false 
 */
bool ParseBoolean(cJSON *node, bool *booleanValue)
{
    if (node != NULL && cJSON_IsBool(node))
    {
        *booleanValue = cJSON_IsTrue(node);
        return true;
    }
    else
    {
        *booleanValue = false;
        return false;
    }
}
/**
 * @brief Parse cJSON number
 * 
 * @param node cJSON object
 * @param num unit32_t variable
 * @return true 
 * @return false 
 */
bool ParseNumber(cJSON *node, uint32_t *num)
{
    if (node != NULL)
    {
        if (cJSON_IsNumber(node))
        {
            int temp_int = node->valueint;
            if (temp_int == -1)
            {
                *num = 0;
                return true;
            }
            else
            {
                *num = temp_int;
                return true;
            }
        }
        else
        {
            *num = 0;
            return false;
        }
    }
    else
    {
        *num = 0;
        return false;
    }
    return false;
}
/**
 * @brief  This function parse float variable from cjson object
 * 
 * @param node cjson object 
 * @param num float variable
 * @return true if successful parsing a float variable
 * @return false if failure parsing a float variable
 *  */
bool ParseFloat(cJSON *node, float *num)
{
    if (node != NULL)
    {
        if (cJSON_IsNumber(node))
        {
            *num = node->valuedouble;
            return true;
        }
        else
        {
            *num = 0.0;
            return false;
        }
    }
    else
    {
        *num = 0.0;
        return false;
    }
}
/**
 * @brief Parse cJSON String
 * 
 * @param node cJSON object
 * @param str string variable
 * @return true 
 * @return false 
 */
bool ParseString(cJSON *node, char *str)
{
    if (node != NULL)
    {
        if (cJSON_IsString(node))
        {
            char *temp_str = node->valuestring;
            if (strlen(temp_str) > 0)
            {
                memcpy(str, temp_str, strlen(temp_str) + 1);
                return true;
            }
            else
            {
                str[0] = '\0';
                return false;
            }
        }
    }
    else
    {
        str[0] = '\0';
        return false;
    }
    return false;
}
void extract_needle_time_parameters()
{
    json_payload.needleTime =
        cJSON_GetObjectItem(json_payload.json_root, "totalNeedleTime");
    ParseString(json_payload.needleTime, device_data.energy_parameter.total_active_needle);
    ESP_LOGE(TAG, "PARSING NEEDLE TIME and it is  Needle Time %s", device_data.energy_parameter.total_active_needle);
}


/**
 * @brief check response from server and do necessary action
 *
 * @param payload
 * @return true
 * @return false
 */
bool consume_http_payload(node_read_t *payload)
{
    bool ret = false;
    json_payload.json_root =
        cJSON_Parse((const char *)payload->http_resp_payload);
    payload->apiId = json_payload.apiId = get_apiId();
    if (!json_payload.apiId)
        goto end;
    int16_t api_resp_temp = json_payload.resp = get_response();
    if (api_resp_temp != 999)
        device_data.api_resp = api_resp_temp;
    // ==================== server v1.3 APIs ===================
    switch (json_payload.apiId)
    {
        case kSessionToken:
            ret = retrieve_access_token();
            break;

        case kScanCard:  // scan card (login/process/unit card)

            ret = scan_card_api_func();
            break;

        case kProcessCardOut:  // process out
                               //  ret = process_card_out_api_func();
            break;

        case kLoginCardOut:  // logout
            ret = logout_card_api_function();
            break;

        case kHeartbeat:
            heartbeat_response_check();
            break;

        case kGetOrderNoOperationIdByDeviceId:
            ret = getOredrOperId();
            ESP_LOGI(TAG, "kGetOrderNoOperationIdByDeviceId");
            break;

        case kHttpErrorResponse:  // HTTP ERROR Response
            ESP_LOGI(TAG, "kHttpErrorResponse %d", api_resp_temp);
            if (api_resp_temp != 999)  // don't show on HMI when response is 999, this randomly keeps printing unnecessarily
                device_data.led_buzz_flag = INVALID_FLAG;
            break;
        case kGetLastLoginRecord:
            ret = scan_card_api_func();
            break;
        case kGetRGBLedParamter:
            extract_rgb_values();
            break;
        case kGetBuzzerParamter:
            extract_buzzer_parameters();
            break;
        case KSendEnergyParameter:
            extract_needle_time_parameters();
            break;
        case kSetRGBLedParameterFlag:
            // todo Need to Write Function
            break;
        case kSetBuzzerParamterFlag:
            // todo Need to Write Function
            break;
        case KGetServerStatus:
            get_server_status();
            break;
        default:
            ret = false;
            break;
    }

end:
    cJSON_Delete(json_payload.json_root);
    set_default_value_of_json_data(&json_payload);
    // free(json_payload.cardType_arr);
    return ret;
}

// get apiId
/**
 * @brief
 *
 * @return api_t
 */
api_t get_apiId()
{
    uint32_t temp_id = 0;

    json_payload.api = cJSON_GetObjectItem(json_payload.json_root, "api");

    if (!ParseNumber(json_payload.api, &temp_id))
    {
        // this could be sessionToken API

        retrieve_access_token();
        return 0;
    }
    else
    {
        return temp_id;
    }
    return 0;
}

// get response
/**
 * @brief
 *
 * @return int16_t
 */
int16_t get_response()
{
    uint32_t temp_num = 0;
    json_payload.response =
        cJSON_GetObjectItem(json_payload.json_root, "response");
    if (!ParseNumber(json_payload.response, &temp_num))
    {
        return 400;
    }

    return (int16_t)temp_num;
}

// get card type
/**
 * @brief
 *
 * @return true
 * @return false
 */
bool get_card_type()  // mem free in consume_http_payload()
{
    json_payload.cardType =
        cJSON_GetObjectItem(json_payload.json_root, "cardType");
    ParseString(json_payload.cardType, json_payload.cardType_arr);
    return true;
}

// receive scan card Id
/**
 * @brief
 *
 * @return true
 * @return false
 */
bool extract_scan_cardId()
{
    char scanCardUID_temp[12] = {0x00};
    json_payload.scanCardUID =
        cJSON_GetObjectItem(json_payload.json_root, "scanCardUID");

    if (ParseString(json_payload.scanCardUID, scanCardUID_temp))
    {
        sscanf(&scanCardUID_temp[0], CARDSTR, &json_payload.cardId[0],
               &json_payload.cardId[1], &json_payload.cardId[2],
               &json_payload.cardId[3], &json_payload.cardId[4]);
    }

    return true;
}

// read last logged in device
/**
 * @brief
 *
 * @return true
 * @return false
 */
bool extract_lastLoggedInDevice()
{
    json_payload.deviceUId =
        cJSON_GetObjectItem(json_payload.json_root, "lastLoggedInDevice");
    if (json_payload.deviceUId == NULL)
        return false;

    char *macAddress_str = cJSON_PrintUnformatted(json_payload.deviceUId);
    unsigned int mac_int[6];
    sscanf(&macAddress_str[1], MACSTR, &mac_int[0], &mac_int[1], &mac_int[2],
           &mac_int[3], &mac_int[4], &mac_int[5]);
    for (size_t i = 0; i < 6; i++)
    {
        json_payload.lastLoggedInDevice[i] = (uint8_t)mac_int[i];
    }
    free(macAddress_str);
    return true;
}

// scanCard api response handle
/**
 * @brief
 *
 * @return true
 * @return false
 */
bool scan_card_api_func()
{
    get_card_type();

    ESP_LOGI(TAG, "Card Type: %s", json_payload.cardType_arr);

    extract_scan_cardId();


    if (json_payload.resp == 1)
    {
        if (strcmp(json_payload.cardType_arr, LOGINCARD) == 0)
        {
            retrieve_login_cardId();
            device_data.login_status  = LOGIN_STATUS;
            device_data.led_buzz_flag = LOGIN_FLAG;

            json_payload.userSNO =
                cJSON_GetObjectItem(json_payload.json_root, "userSNO");
            ParseString(json_payload.userSNO, device_data.lcd_data.userSNO);

            // SaveLoginUserID((uint8_t *)device_data.lcd_data.userSNO);
            // SaveLoginStatus((uint8_t *)LOGIN_STATUS);

            uint32_t unit_produce = 0;
            json_payload.unitProduce =
                cJSON_GetObjectItem(json_payload.json_root, "unitProduce");
            ParseNumber(json_payload.unitProduce, &unit_produce);
            sprintf(device_data.lcd_data.unitProduce, "%u", unit_produce);
        }
        else if (strcmp(json_payload.cardType_arr, PROCESSCARD) == 0)
        {
            retrieve_process_cardId();
            device_data.led_buzz_flag  = PROCESS_FLAG;
            device_data.process_status = ANY_PROCESS;

            json_payload.opId = cJSON_GetObjectItem(json_payload.json_root, "opId");
            ParseString(json_payload.opId, device_data.lcd_data.opId);

            json_payload.orderId =
                cJSON_GetObjectItem(json_payload.json_root, "orderId");
            ParseString(json_payload.orderId, device_data.lcd_data.orderId);
            // uint32_t temp_bundle_size = 0;
            // json_payload.bundleSize =
            //     cJSON_GetObjectItem(json_payload.json_root, "bundleSize");
            // ParseNumber(json_payload.bundleSize, &temp_bundle_size);
            // device_data.lcd_data.bundleSize = temp_bundle_size;
        }
        else if (strcmp(json_payload.cardType_arr, UNITCARD) == 0)
        {

            retrieve_unit_cardId();
            device_data.counter++;
            device_data.led_buzz_flag = UNIT_CARD_FLAG;

            uint32_t earning = 0;
            json_payload.earning =
                cJSON_GetObjectItem(json_payload.json_root, "earning");
            ParseNumber(json_payload.earning, &earning);
            sprintf(device_data.lcd_data.earning, "%u", earning);

            json_payload.bundleSize =
                cJSON_GetObjectItem(json_payload.json_root, "bundleSize");
            ParseNumber(json_payload.bundleSize, &device_data.temp_bundle_size);

            json_payload.unitProduce =
                cJSON_GetObjectItem(json_payload.json_root, "unitProduce");
            ParseNumber(json_payload.unitProduce, &device_data.unit_produce);

            // Production Counter
            sprintf(device_data.lcd_data.bundleSize, "%u", device_data.temp_bundle_size);
            sprintf(device_data.lcd_data.unitProduce, "%u", device_data.unit_produce);

            // Save data to NVS
            // write_counter_value_to_nvs((int16_t)device_data.counter);
        }
        else if (strcmp(json_payload.cardType_arr, UNKNOWNCARD) ==
                 0)  // Same as unit card TODO; optimize
        {
            retrieve_unit_cardId();
            device_data.counter++;
            device_data.led_buzz_flag = UNIT_CARD_FLAG;

            uint32_t earning = 0;
            json_payload.earning =
                cJSON_GetObjectItem(json_payload.json_root, "earning");
            ParseNumber(json_payload.earning, &earning);
            sprintf(device_data.lcd_data.earning, "%u", earning);

            uint32_t unit_produce = 0;
            json_payload.unitProduce =
                cJSON_GetObjectItem(json_payload.json_root, "unitProduce");
            ParseNumber(json_payload.unitProduce, &unit_produce);
            sprintf(device_data.lcd_data.unitProduce, "%u", unit_produce);
        }
        else
        {
            ESP_LOGI(TAG, "INVALID_CARD\n");
            device_data.led_buzz_flag = INVALID_FLAG;
        }
    }
    else if (json_payload.resp == 0)  // auto login failure no action taken
    {
        return true;
    }
    else if (json_payload.resp == 2)
    {
        device_data.led_buzz_flag = INVALID_FLAG;
    }
    else if (json_payload.resp == 3)
    {
        device_data.led_buzz_flag = INVALID_FLAG;
    }
    else if (json_payload.resp == 4)
    {
        device_data.led_buzz_flag = INVALID_FLAG;
    }
    else
    {
        ESP_LOGI(TAG, "response invalid\n");
        device_data.led_buzz_flag = INVALID_FLAG;
        return false;
    }
    return true;
}

// process out api response handle
bool process_card_out_api_func()
{
    device_data.just_woke_up_process_out = false;
    // TODO condition '0' to be removed
    if (json_payload.resp == 1 || json_payload.resp == 0)
    {
        process_out_card_detected();
        ESP_LOGI(TAG, "PROCESS_OUT_CARD\n");

        strcpy(device_data.lcd_data.unitProduce,
               "0");
    }
    else
    {
        return false;
    }
    return true;
}

// logout api response handle
/**
 * @brief
 *
 * @return true
 * @return false
 */
bool logout_card_api_function()
{
    ESP_LOGI(TAG, "LOGOUT_CARD\n");
    device_data.just_woke_up_logout = false;
    // TODO condition '0' to be removed
    // if (json_payload.resp == 1 || json_payload.resp == 0)
    if (json_payload.resp == 1 || json_payload.resp == 0)
    {
        logout_card_detected();
    }
    else
    {
        return false;
    }
    return true;
}
/**
 * @brief
 *
 * @return true
 * @return false
 */
bool getOredrOperId()
{
    json_payload.opId = cJSON_GetObjectItem(json_payload.json_root, "opId");
    ParseString(json_payload.opId, device_data.lcd_data.opId);

    json_payload.orderId =
        cJSON_GetObjectItem(json_payload.json_root, "orderId");
    ParseString(json_payload.orderId, device_data.lcd_data.orderId);
    device_data.process_status = ANY_PROCESS;
    return true;
}
void extract_rgb_values()
{
    cJSON *result = cJSON_GetObjectItem(json_payload.json_root, "result");

    if (result && cJSON_IsArray(result))
    {
        int array_size = cJSON_GetArraySize(result);
        if (array_size <= TOTAL_STATUS)  // Ensure the array size does not exceed TOTAL_STATUS
        {
            for (int i = 0; i < array_size; i++)
            {
                cJSON *item       = cJSON_GetArrayItem(result, i);
                cJSON *id         = cJSON_GetObjectItem(item, "id");
                cJSON *category   = cJSON_GetObjectItem(item, "category");
                cJSON *ledType    = cJSON_GetObjectItem(item, "ledType");
                cJSON *color      = cJSON_GetObjectItem(item, "color");
                cJSON *frequency  = cJSON_GetObjectItem(item, "frequency");
                cJSON *duration   = cJSON_GetObjectItem(item, "duration");
                cJSON *brightness = cJSON_GetObjectItem(item, "brightness");

                if (id && cJSON_IsNumber(id) && category && cJSON_IsString(category) &&
                    ledType && cJSON_IsString(ledType) && color && cJSON_IsString(color) &&
                    frequency && cJSON_IsNumber(frequency) && duration && cJSON_IsNumber(duration) &&
                    brightness && cJSON_IsNumber(brightness))
                {
                    if (memcmp(ledType->valuestring, "BUNDLE_SUCCESS", strlen("BUNDLE_SUCCESS")) == 0)
                    {
                        sscanf(color->valuestring, "{%hhu, %hhu, %hhu}", &(LEDConfig.color[STATUS_LED_SUCCESS].r), &(LEDConfig.color[STATUS_LED_SUCCESS].g), &(LEDConfig.color[STATUS_LED_SUCCESS].b));
                        LEDConfig.blinking_param[STATUS_LED_SUCCESS].frequency = frequency->valueint;
                        LEDConfig.blinking_param[STATUS_LED_SUCCESS].duration  = duration->valueint;
                    }
                    else if (memcmp(ledType->valuestring, "BUNDLE_FAILURE", strlen("BUNDLE_FAILURE")) == 0)
                    {
                        sscanf(color->valuestring, "{%hhu, %hhu, %hhu}", &(LEDConfig.color[STATUS_LED_FAILURE].r), &(LEDConfig.color[STATUS_LED_FAILURE].g), &(LEDConfig.color[STATUS_LED_FAILURE].b));
                        LEDConfig.blinking_param[STATUS_LED_FAILURE].frequency = frequency->valueint;
                        LEDConfig.blinking_param[STATUS_LED_FAILURE].duration  = duration->valueint;
                    }
                    else if (memcmp(ledType->valuestring, "BUNDLE_DEFAULT", strlen("BUNDLE_DEFAULT")) == 0)
                    {
                        sscanf(color->valuestring, "{%hhu, %hhu, %hhu}", &(LEDConfig.color[STATUS_LED_NORMAL].r), &(LEDConfig.color[STATUS_LED_NORMAL].g), &(LEDConfig.color[STATUS_LED_NORMAL].b));
                    }
                    else if (memcmp(ledType->valuestring, "LOGIN_SUCCESS", strlen("LOGIN_SUCCESS")) == 0)
                    {
                        sscanf(color->valuestring, "{%hhu, %hhu, %hhu}", &(LEDConfig.color[USER_LOGIN_LED].r), &(LEDConfig.color[USER_LOGIN_LED].g), &(LEDConfig.color[USER_LOGIN_LED].b));
                    }
                    else if (memcmp(ledType->valuestring, "LOGOUT_SUCCESS", strlen("LOGOUT_SUCCESS")) == 0)
                    {
                        sscanf(color->valuestring, "{%hhu, %hhu, %hhu}", &(LEDConfig.color[USER_LOGOUT_LED].r), &(LEDConfig.color[USER_LOGOUT_LED].g), &(LEDConfig.color[USER_LOGOUT_LED].b));
                    }
                    else if (memcmp(ledType->valuestring, "NETWORK_SUCCESS", strlen("NETWORK_SUCCESS")) == 0)
                    {
                        sscanf(color->valuestring, "{%hhu, %hhu, %hhu}", &(LEDConfig.color[NETWORK_AVAILABLE_LED].r), &(LEDConfig.color[NETWORK_AVAILABLE_LED].g), &(LEDConfig.color[NETWORK_AVAILABLE_LED].b));
                    }
                    else if (memcmp(ledType->valuestring, "NETWORK_FAILURE", strlen("NETWORK_FAILURE")) == 0)
                    {
                        sscanf(color->valuestring, "{%hhu, %hhu, %hhu}", &(LEDConfig.color[NETWORK_UNAVAILABLE_LED].r), &(LEDConfig.color[NETWORK_UNAVAILABLE_LED].g), &(LEDConfig.color[NETWORK_UNAVAILABLE_LED].b));
                    }
                    else if (memcmp(ledType->valuestring, "PROGRAMMER", strlen("PROGRAMMER")) == 0)
                    {
                        sscanf(color->valuestring, "{%hhu, %hhu, %hhu}", &(LEDConfig.color[PROGRAMMER].r), &(LEDConfig.color[PROGRAMMER].g), &(LEDConfig.color[PROGRAMMER].b));
                    }
                    LEDConfig.brightness = brightness->valueint;
                }
            }
            is_first_time_rgb_parameter_get           = true;
            device_data.is_rgb_parameter_set_required = false;
            if (xSemaphoreTake(xInstantNodeWriteFunc_M, portMAX_DELAY))
            {
                instant_node_write_task(kSetRGBLedParameterFlag);
                xSemaphoreGive(xInstantNodeWriteFunc_M);
            }
        }
        else
        {
            printf("Array size exceeds TOTAL_STATUS.\n");
        }
    }
    else
    {
        printf("Invalid JSON format.\n");
    }
}
void extract_buzzer_parameters()
{
    cJSON *result = cJSON_GetObjectItem(json_payload.json_root, "result");
    if (result && cJSON_IsArray(result))
    {
        int array_size = cJSON_GetArraySize(result);
        if (array_size <= BUZZER_STATUS)  // Ensure the array size does not exceed TOTAL_STATUS
        {
            for (int i = 0; i < array_size; i++)
            {
                cJSON *item                    = cJSON_GetArrayItem(result, i);
                cJSON *frequency               = cJSON_GetObjectItem(item, "frequency");
                cJSON *duration                = cJSON_GetObjectItem(item, "duration");
                cJSON *heartBeatTime           = cJSON_GetObjectItem(item, "heartBeatTime");
                cJSON *operatorNonActivityTime = cJSON_GetObjectItem(item, "operatorNonActivityTime");
                if (frequency && cJSON_IsNumber(frequency) && duration && cJSON_IsNumber(duration))
                {
                    buzzerParamConfig[i].buzzerDuration  = duration->valueint;
                    buzzerParamConfig[i].buzzerFrequency = frequency->valueint;
                    if (heartBeatTime && cJSON_IsNumber(heartBeatTime))
                    {
                        device_data.heart_beat_task_time = heartBeatTime->valueint;
                    }
                    if (operatorNonActivityTime && cJSON_IsNumber(operatorNonActivityTime))
                    {
                        device_data.operator_non_activity_time = operatorNonActivityTime->valueint;
                        if (device_data.operator_non_activity_time == 0)
                        {
                            device_data.operator_non_activity_time = 720;
                        }
                    }
                    printf("Frequency: %d, Duration: %d,heart_beat_task_time: %d\n",
                           buzzerParamConfig[i].buzzerDuration,
                           buzzerParamConfig[i].buzzerFrequency, device_data.heart_beat_task_time);
                }
            }
            is_first_time_buzzer_parameter_get           = true;
            device_data.is_buzzer_parameter_set_required = 0;
            if (xSemaphoreTake(xInstantNodeWriteFunc_M, portMAX_DELAY))
            {
                instant_node_write_task(kSetBuzzerParamterFlag);
                xSemaphoreGive(xInstantNodeWriteFunc_M);
            }
        }
        else
        {
            ESP_LOGE(TAG, "Array size exceeds TOTAL_STATUS.\n");
        }
    }
    else
    {
        ESP_LOGE(TAG, "Invalid JSON format.\n");
    }
}
/**
 * @brief
 *
 * @return true
 * @return false
 */
bool heartbeat_response_check()
{
    device_data.rgb_led_flag = STATUS_LED_NORMAL;
    getOredrOperId();


    //////////////////////////////////////date and time/////////////////////////////////////////
    struct tm time_struct;
    char current_server_time[100] = {0};

    memset(&time_struct, 0, sizeof(time_struct));

    cJSON *timeNode = cJSON_GetObjectItem(json_payload.json_root, "currentDateTime");

    if (cJSON_IsString(timeNode))
    {
        strncpy(current_server_time,
                timeNode->valuestring,
                sizeof(current_server_time) - 1);

        ESP_LOGI(TAG, "Server time: %s", current_server_time);
        if (device_data.is_time_fetched_from_server == false)
        {
            if (strptime(current_server_time, "%Y-%m-%dT%H:%M:%S", &time_struct))
            {

                uint32_t microseconds = 0;
                sscanf(current_server_time,
                       "%*d-%*d-%*dT%*d:%*d:%*d.%u",
                       &microseconds);

                setenv("TZ", "UTC0", 1);
                tzset();

                time_t epoch = mktime(&time_struct);

                setting_system_time_from_server(epoch, microseconds);
                device_data.is_time_fetched_from_server = true;
            }
        }
    }

    ////////////////////////////////////////////////////////////////////////////////////////////
    // memset(current_server_time, 0, sizeof(current_server_time));
    // json_payload.currentTimeDate = cJSON_GetObjectItem(json_payload.json_root, "currentDateTime");

    // if (ParseString(json_payload.currentTimeDate, current_server_time))
    // {
    //     // Convert string to uint64_t if it's a number
    //     time_value = strtoull(current_server_time, &endptr, 10);
    //      printf("Converted value: %" PRIu64 "\n", time_value);
    //     // Check if the conversion was successful
    //     if (*endptr == '\0')
    //     {
    //         printf("Converted value: %" PRIu64 "\n", time_value);
    //         setting_system_time_from_server(time_value, 0);
    //     }
    //     else
    //     {
    //         // If not a number, keep it as a string
    //         ESP_LOGW(TAG, "Not a number: %s\n", current_server_time);
    //         if (strptime(current_server_time, "%Y-%m-%dT%H:%M:%S", &time_struct) != NULL)
    //         {
    //             unsigned long microseconds;
    //             sscanf(current_server_time, "%*d-%*d-%*dT%*d:%*d:%*d.%6lu", &microseconds);
    //             time_t unix_seconds = mktime(&time_struct);
    //             // Add 5*60*60 to second because pakistan time is 5 hours behind the unix time
    //             // unix_seconds = unix_seconds - 18000;
    //             setting_system_time_from_server(unix_seconds, microseconds);
    //         }
    //         else
    //         {
    //             fprintf(stderr, "Error parsing timestamp\n");
    //             return EXIT_FAILURE;
    //         }
    //     }
    //     device_data.is_time_fetched_from_server = true;
    // }


    json_payload.machineId = cJSON_GetObjectItem(json_payload.json_root, "machineId");
    ParseString(json_payload.machineId, device_data.lcd_data.machineId);
    json_payload.setInitalCurrent = cJSON_GetObjectItem(json_payload.json_root, "initialCurrent");
    ParseFloat(json_payload.setInitalCurrent, &device_data.energy_parameter.initial_current);
    json_payload.setMaximumCurrent = cJSON_GetObjectItem(json_payload.json_root, "maxCurrent");
    ParseFloat(json_payload.setMaximumCurrent, &device_data.energy_parameter.maximum_current);
    if (is_first_time_rgb_parameter_get == true)
    {
        json_payload.setRGBColor = cJSON_GetObjectItem(
            json_payload.json_root, "color");
        ParseNumber(json_payload.setRGBColor, &device_data.is_rgb_parameter_set_required);
    }
    if (is_first_time_buzzer_parameter_get == true)
    {
        json_payload.setBuzzer = cJSON_GetObjectItem(
            json_payload.json_root, "buzzer");
        ParseNumber(json_payload.setBuzzer, &device_data.is_buzzer_parameter_set_required);
    }
    if (device_data.is_rgb_parameter_set_required == 1)
    {
        if (xSemaphoreTake(xInstantNodeWriteFunc_M, portMAX_DELAY))
        {
            instant_node_write_task(kGetRGBLedParamter);
            xSemaphoreGive(xInstantNodeWriteFunc_M);
        }
    }
    else
    {
        //CXX COMPILER
    }
    if (device_data.is_buzzer_parameter_set_required == 1)
    {
        if (xSemaphoreTake(xInstantNodeWriteFunc_M, portMAX_DELAY))
        {
            instant_node_write_task(kGetBuzzerParamter);
            xSemaphoreGive(xInstantNodeWriteFunc_M);
        }
    }
    else
    {
        //CXX COMPILER
    }
    return true;
}

// reset logout card and set led-buzzer response
/**
 * @brief
 *
 * @return true
 * @return false
 */
bool logout_card_detected()
{
    memset(device_data.card_data.currLoginCard, 0, CARD_ID_SIZE);
    ESP_LOGE(TAG, "LOGOUT CARD DETECTED");
    SaveLoginCardUID(device_data.card_data.currLoginCard);
    // SaveLoginStatus((uint8_t *)LOGOUT_STATUS);
    device_data.login_status  = LOGOUT_STATUS;
    device_data.led_buzz_flag = LOGOUT_FLAG;
    device_data.counter       = 0;
    return true;
}

// reset process-out card and set led-buzzer response
/**
 * @brief
 *
 * @return true
 * @return false
 */
bool process_out_card_detected()
{
    memset(device_data.card_data.currProcessCard, 0, CARD_ID_SIZE);
    device_data.process_status = NO_PROCESS;
    device_data.led_buzz_flag  = PROCESS_CANCEL_FLAG;  // todo
    device_data.counter        = 0;
    return true;
}

// save login card
/**
 * @brief
 *
 * @return true
 * @return false
 */
bool retrieve_login_cardId()
{
    for (size_t i = 0; i < 5; i++)
        json_payload.temp_cardId[i] = (uint8_t)json_payload.cardId[i];

    memcpy(device_data.card_data.currLoginCard, json_payload.temp_cardId,
           CARD_ID_SIZE);
    SaveLoginCardUID(device_data.card_data.currLoginCard);
    return true;
}

// save process card
/**
 * @brief
 *
 * @return true
 * @return false
 */
bool retrieve_process_cardId()
{
    for (size_t i = 0; i < 5; i++)
        json_payload.temp_cardId[i] = (uint8_t)json_payload.cardId[i];
    memcpy(device_data.card_data.currProcessCard, json_payload.temp_cardId,
           CARD_ID_SIZE);
    return true;
}

/**
 * @brief
 *
 * @return true
 * @return false
 */
bool retrieve_unit_cardId()
{
    for (size_t i = 0; i < 5; i++)
        json_payload.temp_cardId[i] = (uint8_t)json_payload.cardId[i];
    memcpy(device_data.card_data.currUnitCard, json_payload.temp_cardId,
           CARD_ID_SIZE);
    return true;
}
/**
 * @brief This function used to save the resposnse
 *
 * @return true
 * @return false
 */
bool retrieve_access_token()
{
    json_payload.accessToken =
        cJSON_GetObjectItem(json_payload.json_root, "token");

    if (ParseString(json_payload.accessToken, device_data.access_token))
    {
        device_data.is_access_token_received = true;
    }

    ESP_LOGI(TAG, "token: %s", device_data.access_token);
    return true;
}
void get_server_status()
{
    uint8_t status = 0;
    json_payload.offlineBackupStatus =
        cJSON_GetObjectItem(json_payload.json_root, "response code");

    if (ParseNumber(json_payload.offlineBackupStatus, &status))
    {
        if (status == 1)
        {
            device_data.is_socket_connected = true;
        }
    }
    else
    {
    }
}

// reset json parameter's structure
/**
 * @brief
 *
 * @param data
 * @return true
 * @return false
 */
bool set_default_value_of_json_data(node_read_json_data_t *data)
{
    data->json_root   = NULL;
    data->api         = NULL;
    data->accessToken = NULL;
    data->scanCardUID = NULL;
    data->cardType    = NULL;
    data->response    = NULL;
    data->deviceUId   = NULL;

    memset(data->cardType_arr, 0x00, sizeof(data->cardType_arr));
    data->deviceDashBoardControlStatus = NULL;
    memset(data->cardId, 0, sizeof(data->cardId));
    memset(data->temp_cardId, 0, sizeof(data->temp_cardId) * sizeof(int));

    memset(data->lastLoggedInDevice, 0, sizeof(data->cardId));
    return true;
}
/**
 * @brief
 *
 * @param self
 * @return true
 * @return false
 */
bool remove_double_quotes(char *self)
{
    int i = 0;
    if (self[0] != 0x22)  // ascii code for ' " ' is 0x22
    {
        return false;
    }

    while (self[i] != '\0')
    {
        self[i] = self[i + 1];
        i++;
    }
    self[i - 2] = '\0';
    return true;
}