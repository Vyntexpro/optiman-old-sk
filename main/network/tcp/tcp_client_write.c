#include "tcp/tcp_client_write.h"
#include "mesh/mesh_definitions.h"
#include "queues.h"
#include "sdkconfig.h"
#include "semaphore_mutex.h"
#include "string.h"
#include "tcp/tcp_client_write_bts.h"
#include "tcp/tcp_client_read_bts.h"
#include "tcp/tcp_definitions.h"


static const char *TAG = "TCP WRITE:";
tcp_write_t tcpWrite;
// tcp_read_t tcpRead;
char *tcpReadBuffer = NULL;
char data[TCP_WRITE_SIZE];

void setDefaultValuesforReadWriteBuffer(tcp_write_t *data_ptr);
void tcpClientReadWriteTask(void);

void tcp_client_read_write_init(void)
{
    xTaskCreatePinnedToCore(tcpClientReadWriteTask, "tcpClientReadWriteTask", 8 * 1024,
                            NULL, CONFIG_TASK_DEFAULT_PRIORITY + 4, &xTcpWriteTask, 0);
}

void tcpClientReadWriteTask(void)
{
    ESP_LOGD(TAG, "TCP client write task is running");
    uint16_t status_code = 0;
    while (1)
    {
        if (device_data.is_wifi_connected)
        {
            if (xQueueReceive(Q_node_tcp_write, data, portMAX_DELAY) == pdFALSE)
                continue;
            ESP_LOGW(TAG, "=============================== HTTP Request Sending By Device  =============================== \n");
            ESP_LOGW("", "%s\n", data);
            status_code = socketCommunicationTransfer(data, strlen(data), &tcpReadBuffer);
            if (tcpReadBuffer != NULL)
            {
                if (status_code >= 100 && status_code <= 599)
                {
                    parse_data_and_send_to_node(tcpReadBuffer);
                }
                else
                {
                    ESP_LOGE(TAG, "Response is not valid HTTP response");
                    
                }
                free(tcpReadBuffer);
                tcpReadBuffer = NULL;
            }
        }
        vTaskDelay(1000 / portTICK_PERIOD_MS);
    }
    ESP_LOGD(TAG, "TCP client write task is exit");
    vTaskDelete(NULL);
}
