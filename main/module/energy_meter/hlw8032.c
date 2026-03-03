/**
 * @file hlw8032.c
 * @author your name (you@domain.com)
 * @brief 
 * @version 0.1
 * @date 2023-08-30
 * 
 * @copyright Copyright (c) 2023
 * 
 */
#include <cJSON.h>
// ESP IDF LIB
#include "driver/gpio.h"
#include "driver/uart.h"
#include "esp_log.h"

//APPLICATION LIB
#include "energy_meter/hlw8032.h"
#include "energy_meter/hlw8032_bts.h"
#include "fram/fram.h"
#include "queues.h"

static const char *TAG = "HLW TASK:";
#define ENABLE_HLW8032
#ifdef ENABLE_HLW8032

#define NEW_READING_INTERVAL 50
static QueueHandle_t uart1_queue;
uint8_t regData[400]    = {0x00};
const uint8_t pattern[] = "{\"ip\"";
/**
 * @brief 
 * 
 * @param data 
 * @return true 
 * @return false 
 */
static bool detectSsid(uint8_t *data, size_t dataLength)
{
    // Ensure that the data length is at least as long as the pattern
    // printf("Pattern %s\n", pattern);
    if (dataLength < sizeof(pattern))
    {
        // printf("Not Detect111\n");
        return false;
    }
    // Use memcmp to compare the data with the pattern
    if (memcmp(data, pattern, strlen((char *)pattern)) == 0)
    {
        printf("Detect\n");
        return true;
    }
    else
    {
        // printf("Not Detect2222\n");
        return false;
    }
}
static void parse_json_data(const char *data)
{
    cJSON *root = cJSON_Parse(data);
    if (root == NULL)
    {
        ESP_LOGE(TAG, "Error parsing JSON");
        return;
    }

    cJSON *ip_item       = cJSON_GetObjectItem(root, "ip");
    cJSON *ssid_item     = cJSON_GetObjectItem(root, "ssid");
    cJSON *password_item = cJSON_GetObjectItem(root, "pswd");

    if ((ssid_item != NULL && ssid_item->type == cJSON_String) &&
        (password_item != NULL && password_item->type == cJSON_String) &&
        (ip_item != NULL && ip_item->type == cJSON_String))
    {
        char *ip = ip_item->valuestring;
        ESP_LOGI(TAG, "IP: %s\n", ip_item->valuestring);
        char *ssid = ssid_item->valuestring;
        ESP_LOGI(TAG, "SSID: %s\n", ssid);
        char *password = password_item->valuestring;
        ESP_LOGI(TAG, "Password: %s\n", password);

        SetWifiCredential(ssid, password);
        SetIpAddress(ip);
    }
    cJSON_Delete(root);
    uart_flush(EX_UART_NUM_HLW);
    ESP_LOGI(TAG, "[UART DATA]: END");
    char res[] = "ok";
    gpio_reset_pin(27);
    uart_set_pin(EX_UART_NUM_HLW, HLW_TXD, HLW_RXD, HLW_RTS, HLW_CTS);
    uart_write_bytes(EX_UART_NUM_HLW, res, strlen(res));
    uart_flush_input(EX_UART_NUM_HLW);
    xQueueReset(uart1_queue);
}
/**
 * @brief 
 * 
 * @param pvParameters 
 */
void hlw_task(void *pvParameters)
{
    uart_event_t event;
    uint32_t prev_time = 0;
    uint32_t curr_time = 0;
    relay_init();
    relay_state(true);
    int len;
    ESP_LOGI(TAG, "is Starting ..");
    while (1)
    {
        //Waiting for UART event.
        if (xQueueReceive(uart1_queue, (void *)&event, (TickType_t)100))
        {
            switch (event.type)
            {
                case UART_DATA:
                    // ESP_LOGI(TAG, "[UART DATA]: %d", event.size);
                    memset(regData, 0, sizeof(regData));
                    len          = uart_read_bytes(EX_UART_NUM_HLW, regData, event.size, portMAX_DELAY);
                    regData[len] = '\0';
                    // printf("%s\n", regData);
                    if (detectSsid(regData, len))
                    {
                        parse_json_data((char *)regData);
                        esp_restart();
                    }

                    else
                    {
                        curr_time = (uint32_t)(esp_timer_get_time() / 1000);
                        if (abs(curr_time - prev_time) < NEW_READING_INTERVAL)
                            break;
                        else
                            prev_time = curr_time;
                        if (event.size >= 24)
                        {
                            hlw_data_handle(regData, (uint8_t)event.size);
                        }
                        uart_flush_input(EX_UART_NUM_HLW);
                        xQueueReset(uart1_queue);
                    }
                    break;
                //Event of HW FIFO overflow detected
                case UART_FIFO_OVF:
                    ESP_LOGI(TAG, "hw fifo overflow");
                    uart_flush_input(EX_UART_NUM_HLW);
                    xQueueReset(uart1_queue);
                    break;
                //Event of UART ring buffer full
                case UART_BUFFER_FULL:
                    ESP_LOGI(TAG, "ring buffer full");
                    uart_flush_input(EX_UART_NUM_HLW);
                    xQueueReset(uart1_queue);
                    break;
                // Event of UART RX break detected
                case UART_BREAK:
                    // ESP_LOGI(TAG, "uart rx break");
                    break;
                // Event of UART parity check error
                case UART_PARITY_ERR:
                    ESP_LOGI(TAG, "uart parity error");
                    break;
                // Event of UART frame error
                case UART_FRAME_ERR:
                    ESP_LOGI(TAG, "uart frame error");
                    break;
                default:
                    ESP_LOGI(TAG, "uart event type: %d", event.type);
                    break;
            }
        }
        vTaskDelay(20 / portTICK_RATE_MS);
    }
    vTaskDelete(NULL);
}

void hlw_init(void)
{

    /* Configure parameters of an UART driver,
     * communication pins and install the driver */
    uart_config_t uart_config = {
        .baud_rate = 4800,  // for hlw8032
        .data_bits = UART_DATA_8_BITS,
        .parity    = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
    };


    //Set UART pins (using UART0 default pins ie no changes.)
    uart_set_pin(EX_UART_NUM_HLW, HLW_TXD, HLW_RXD, HLW_RTS, HLW_CTS);

    //Install UART driver, and get the queue.
    uart_driver_install(EX_UART_NUM_HLW, RD_BUF_SIZE_HLW * 2, RD_BUF_SIZE_HLW * 2, 20, &uart1_queue, 0);

    uart_param_config(EX_UART_NUM_HLW, &uart_config);
    //Create a task to handler UART event from ISR
    xTaskCreatePinnedToCore(hlw_task, "hlw_task", RD_BUF_SIZE_HLW * 4, NULL, (CONFIG_TASK_DEFAULT_PRIORITY - 2), NULL, tskNO_AFFINITY);
}

#endif