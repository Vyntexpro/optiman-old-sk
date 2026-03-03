#include "mesh/node_dev_read.h"
#include "main.h"
#include "mesh/mesh_definitions.h"
#include "mesh/node_dev_read_bts.h"
#include "network_definitions.h"
#include "queues.h"
#include "sdkconfig.h"
#include "semaphore_mutex.h"


static const char *TAG = "Node Read:";
void node_read_task(void *arg);

void node_read_init()
{
    xTaskCreate(node_read_task, "node_read_task", 20 * 1024,
                NULL, CONFIG_TASK_DEFAULT_PRIORITY+3, &xNodeReadTask);
}

void node_read_task(void *arg)
{
    // uint32_t size                    = HTTP_RESP_PAYLOAD_SIZE;

    while (1)
    {
        ESP_LOGI(TAG, "Node read task is running");
        if (xQueueReceive(Q_node_tcp_read, node_read.http_resp_payload, portMAX_DELAY) == pdTRUE)
        {
            consume_http_payload(&node_read);
            if (node_read.apiId != kHeartbeat && node_read.apiId != kNone)
                xQueueSendToBack(Q_led, &device_data.led_buzz_flag, 100 / portTICK_RATE_MS);
            if (device_data.led_buzz_flag == INVALID_FLAG)
            {
                device_data.led_buzz_flag = NONE_FLAG;
                device_data.rgb_led_flag  = ERROR_SCAN_FLAG;
                device_data.lcd_msg_flag  = MSG_INVALID_CARD;
                xTaskNotifyGive(xBuzzerTask);
                ESP_LOGI(TAG, "MSG_INVALID_CARD");
            }
            else if (device_data.led_buzz_flag == LOGIN_FLAG || device_data.led_buzz_flag == PROCESS_FLAG ||
                     device_data.led_buzz_flag == UNIT_CARD_FLAG || device_data.led_buzz_flag == LOGOUT_FLAG ||
                     device_data.led_buzz_flag == PROCESS_CANCEL_FLAG)
            {
                device_data.led_buzz_flag = NONE_FLAG;
                device_data.rgb_led_flag  = SUCCESSFUL_SCAN_FLAG;
                device_data.lcd_msg_flag  = MSG_SUCCESS;
                xTaskNotifyGive(xBuzzerTask);
                ESP_LOGI(TAG, "MSG_SUCCESS");
            }
        }
    }

    ESP_LOGW(TAG, "Note read task is exit");
    vTaskDelete(NULL);
}