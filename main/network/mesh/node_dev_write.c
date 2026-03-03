#include "mesh/node_dev_write.h"
#include "fram/fram.h"
#include "freertos/projdefs.h"
#include "mesh/node_dev_write_bts.h"
#include "sdkconfig.h"
#include "semaphore_mutex.h"
#include "server_api/server_api_bts.h"
#include "tcp/tcp_definitions.h"

static const char *TAG   = "node_write_task:";
static bool history_flag = false;
static int Queue_size    = 0;

void node_write_task(void *arg);
void instant_node_write_task(api_t api);
void node_History_write_task();
void node_write_init()
{
    xTaskCreate(node_write_task, "node_write_task", 20 * 1024,
                NULL, CONFIG_TASK_DEFAULT_PRIORITY, &xNodeWriteTask);
    if (CheckCRC())
    {
        xTaskCreate(node_History_write_task, "node_History_write_task", 20 * 1024,
                    NULL, CONFIG_TASK_DEFAULT_PRIORITY, &xNodeWriteTask);
    }
    else
    {
        ESP_LOGE(TAG, "Reading Error No FRAM is Present");
    }
}
void node_History_write_task()
{
    vTaskDelay(1000 / portTICK_PERIOD_MS);
    PerformNvsFramParameter(false);
    if (fram_config.pending_event <= 0)
    {
        ESP_LOGE(TAG, "No History Present");
        memset(device_data.card_data.currLoginCard, 0, CARD_ID_SIZE);
        SaveLoginCardUID(device_data.card_data.currLoginCard);
        device_data.login_status = LOGOUT_STATUS;
    }
    while (1)
    {
        if ((fram_config.pending_event) && device_data.is_access_token_received && device_data.is_socket_connected)
        {
            vTaskDelay(7000 / portTICK_PERIOD_MS);
            ESP_LOGE(TAG, "GETTING DATA FROM FRAM %d", fram_config.pending_event);
            device_data.lcd_msg_flag = MSG_SEND_REC;
            device_data.rgb_led_flag = SAVED_IN_FRAM;
            xTaskNotifyGive(xBuzzerTask);
             vTaskDelay(5000 / portTICK_PERIOD_MS);
            
            uint8_t card_uid[5] = {0x00};
            GetLoginCardUID(device_data.card_data.currLoginCard);
            device_data.unix_history_time = 0;
            RetriveHistoryDataFromFram(card_uid, &device_data.unix_history_time);
            ESP_LOGD(TAG, "GETTING DATA FROM FRAM TIME STAMP %lld", device_data.unix_history_time);
            device_data.login_status = LOGIN_STATUS;
            history_flag             = true;
            device_data.is_Online    = false;
            xQueueSendToBack(Q_rfid, card_uid, 3000 / portTICK_RATE_MS);
            vTaskDelay(200 / portTICK_PERIOD_MS);
        }
        else if (history_flag && (fram_config.pending_event == pdFALSE))
        {
            vTaskDelay(200 / portTICK_PERIOD_MS);
            ESP_LOGE(TAG, "All The History Transferred from the device");
            history_flag          = false;
            device_data.is_Online = true;
        }
        vTaskDelay(50 / portTICK_PERIOD_MS);
    }
}

/**
 * @brief function to receive scanned card data and send to instant write task 
 * */
void node_write_task(void *arg)
{
    // This delay to ensure device gets logged off after restart
    vTaskDelay(6000 / portTICK_PERIOD_MS);


    while (1)
    {
        BaseType_t q_ret = xQueueReceive(Q_rfid, device_data.card_data.currScannedCard, portMAX_DELAY);

        if (q_ret != pdTRUE)
        {
            vTaskDelay(10 / portTICK_PERIOD_MS);
            continue;
        }
        GetLoginCardUID(device_data.card_data.currLoginCard);

        if (memcmp(device_data.card_data.prevScannedCard, device_data.card_data.currScannedCard, CARD_ID_SIZE) == 0)
        {
            if (device_data.login_status == LOGIN_STATUS &&
                memcmp(device_data.card_data.currLoginCard, device_data.card_data.currScannedCard, CARD_ID_SIZE) != 0 &&
                memcmp(device_data.card_data.currProcessCard, device_data.card_data.currScannedCard, CARD_ID_SIZE) != 0)
            {
            }
        }
        memcpy(device_data.card_data.prevScannedCard, device_data.card_data.currScannedCard, CARD_ID_SIZE);
        if (xSemaphoreTake(xInstantNodeWriteFunc_M, portMAX_DELAY))
        {

            instant_node_write_task(decide_api_to_call(device_data.card_data.currScannedCard));

            xSemaphoreGive(xInstantNodeWriteFunc_M);
        }


        vTaskDelay(100 / portTICK_RATE_MS);
    }

    ESP_LOGW(TAG, "NODE task is exit");
    vTaskDelete(NULL);
}

/**
 * @brief Actual funcion to write Data from node instantly
 **/
void instant_node_write_task(api_t api)
{
   
    

        node_write.apiId = api;
        make_http_payload(api, node_write.http_req_payload);  //fill payload buffer
        make_http_request(&node_write);
        node_write.http_req_payload != NULL ? free(node_write.http_req_payload) : 1;
        Queue_size = uxQueueSpacesAvailable(Q_node_tcp_write);
        if (Queue_size > 0)
        {
            xQueueSendToBack(Q_node_tcp_write, node_write.http_request, 1000 / portTICK_RATE_MS);
        }
    
}