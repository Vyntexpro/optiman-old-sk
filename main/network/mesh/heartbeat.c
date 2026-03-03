/**
 * @file heartbeat.c
 * @brief 
 * @version 2.0.0
 * @date 2023-05-12
 * 
 * @ copyright --->  EPTeck Tecnologies Gmbh   2023
 * 
 */
#include "mesh/heartbeat.h"
#include "esp_log.h"
#include "mesh/node_dev_write.h"
#include "network_definitions.h"
#include "semaphore_mutex.h"
#include "tcp/tcp_definitions.h"

static const char *TAG = "HEARTBEAT_TASK";

static bool is_login_check_required = true;
static bool disconnectivity_flag    = false;

#define LOGIN_CHECK_INTERVAL_MS         (30 * 1000)  // 1/2 minute
#define WIFI_RECONNECT_DELAY_MS         (2000)
#define SERVER_STATUS_CHECK_INTERVAL_MS (2*60*1000)

static void SafeSemaphoreTakeAndGive(SemaphoreHandle_t semaphore, void (*task_function)(void))
{
    if (semaphore && xSemaphoreTake(semaphore, portMAX_DELAY))
    {
        task_function();
        xSemaphoreGive(semaphore);
    }
}

// Task function declarations
static void PerformLoginCheck(void);
static void SendHeartbeat(void);
static void CheckServerStatus(void);
static void CheckServerStatus_1(void);
static void MonitorConnectivity(void *param);

/**
 * @brief Periodic login check task based on connectivity status
 * @param param Pointer to task parameters
 */
void auto_login_task(void *param)
{
    // Initial delay to ensure device logs off after restart
    while (!device_data.is_access_token_received)
    {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
    vTaskDelay(pdMS_TO_TICKS(WIFI_RECONNECT_DELAY_MS));

    for (;;)
    {
        if (is_login_check_required)
        {
            vTaskDelay(pdMS_TO_TICKS(2000));
            is_login_check_required = false;
            SafeSemaphoreTakeAndGive(xInstantNodeWriteFunc_M, PerformLoginCheck);
        }
        vTaskDelay(pdMS_TO_TICKS(2000));
        MonitorConnectivity(NULL);
        // vTaskDelay(pdMS_TO_TICKS(2000));
        // if ((device_data.login_status != LOGIN_STATUS) && device_data.is_socket_connected)
        // {
        //     vTaskDelay(pdMS_TO_TICKS(2000));
        //     ESP_LOGE(TAG, "Auto Login API \n\n");
        //     SafeSemaphoreTakeAndGive(xInstantNodeWriteFunc_M, PerformLoginCheck);
        // }
        // if (device_data.is_access_token_received && device_data.is_socket_connected)
        // {
        //     ESP_LOGE(TAG, "Network Status API -1 \n\n");
        //     SafeSemaphoreTakeAndGive(xInstantNodeWriteFunc_M, CheckServerStatus_1);
        // }

        vTaskDelay(pdMS_TO_TICKS(LOGIN_CHECK_INTERVAL_MS));
    }
}

/**
 * @brief Heartbeat task that sends periodic heartbeats based on configured interval
 * @param param Pointer to task parameters
 */
void heartbeat_task(void *param)
{
    // Wait until access token is received
    while (!device_data.is_access_token_received)
    {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
    vTaskDelay(pdMS_TO_TICKS(WIFI_RECONNECT_DELAY_MS));

    for (;;)
    {
        if (device_data.is_access_token_received)
        {
            SafeSemaphoreTakeAndGive(xInstantNodeWriteFunc_M, SendHeartbeat);
        }
        ESP_LOGE(TAG, "Time of the Heartbeat %d\n\n", device_data.heart_beat_task_time);
        vTaskDelay(pdMS_TO_TICKS((device_data.heart_beat_task_time * 1000)));
    }
}

/**
 * @brief Task to periodically check the server status if there are pending events
 * @param param Pointer to task parameters
 */
void network_status_check(void *param)
{
    while (!device_data.is_access_token_received)
    {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
    vTaskDelay(pdMS_TO_TICKS(WIFI_RECONNECT_DELAY_MS));

    for (;;)
    {

        if (device_data.is_access_token_received && (!device_data.is_socket_connected))
        {
            ESP_LOGE(TAG, "Network Status API \n\n");
            //SafeSemaphoreTakeAndGive(xInstantNodeWriteFunc_M, CheckServerStatus);
             SafeSemaphoreTakeAndGive(xInstantNodeWriteFunc_M, SendHeartbeat);
        }

        vTaskDelay(pdMS_TO_TICKS(SERVER_STATUS_CHECK_INTERVAL_MS));
    }
}

/**
 * @brief Connectivity monitor for WiFi disconnectivity and login status
 * @param param Pointer to task parameters
 */
static void MonitorConnectivity(void *param)
{
    if (!device_data.is_wifi_connected && !disconnectivity_flag)
    {
        disconnectivity_flag = true;
    }
    else if (device_data.is_wifi_connected && disconnectivity_flag)
    {
        disconnectivity_flag    = false;
        is_login_check_required = true;
    }
}

/**
 * @brief Send last login request to the server
 */
static void PerformLoginCheck(void)
{
    instant_node_write_task(kGetLastLoginRecord);
}

/**
 * @brief Send heartbeat signal to the server
 */
static void SendHeartbeat(void)
{
    instant_node_write_task(kHeartbeat);
}

/**
 * @brief Retrieve server status in case of pending events
 */
static void CheckServerStatus(void)
{
    //instant_node_write_task(KGetServerStatus);
    vTaskDelay(1000 / portTICK_PERIOD_MS);   // Delay
    instant_node_write_task(kSessionToken);  // we added it
}
static void CheckServerStatus_1(void)
{
    instant_node_write_task(KGetServerStatus);
}

static void LogoutUserTask(void)
{
    instant_node_write_task(kLoginCardOut);
}

void operator_monitoring_task()
{
    TickType_t last_notification_time = xTaskGetTickCount();  // Initialize the counter

    vTaskDelay(5000 / portTICK_PERIOD_MS);  // Delay for the system to properly initialize

    while (1)
    {
        if (device_data.is_socket_connected && device_data.is_access_token_received)
        {
            // Wait for notification with a 1-second interval
            if (ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(1000)))
            {
                // Reset the notification counter if notification is received
                ESP_LOGE(TAG, "Notification received");
                last_notification_time = xTaskGetTickCount();
            }
            else
            {
                // Check if 15 seconds have passed since the last notification
                if ((xTaskGetTickCount() - last_notification_time) >= (((device_data.operator_non_activity_time * 1000) / portTICK_PERIOD_MS) * 60))
                {
                    if ((device_data.login_status == LOGIN_STATUS) && (fram_config.pending_event <= 0))
                    {
                        ESP_LOGE(TAG, "Notification is not received going to logout");
                        SafeSemaphoreTakeAndGive(xInstantNodeWriteFunc_M, LogoutUserTask);
                    }
                }
            }
        }

        vTaskDelay(1000 / portTICK_PERIOD_MS);  // Delay to control task execution frequency
    }
}

/**
 * @brief Initialize heartbeat and network tasks
 */
void heartbeat_init(void)
{
    xTaskCreate(auto_login_task, "auto_login_task", 4 * 1024, NULL, CONFIG_TASK_DEFAULT_PRIORITY - 2, NULL);
    xTaskCreate(heartbeat_task, "heartbeat_task", 4 * 1024, NULL, CONFIG_TASK_DEFAULT_PRIORITY - 4, NULL);
    xTaskCreate(network_status_check, "network_status_check", 4 * 1024, NULL, CONFIG_TASK_DEFAULT_PRIORITY - 1, NULL);
    xTaskCreate(operator_monitoring_task, "operator_monitoring_task", 4 * 1024, NULL, CONFIG_TASK_DEFAULT_PRIORITY - 3, &xOperatorMonitorTask);
}
