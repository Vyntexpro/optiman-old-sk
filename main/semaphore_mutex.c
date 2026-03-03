#include "semaphore_mutex.h"
#include "esp_log.h"

TaskHandle_t xNodeWriteTask;
TaskHandle_t xNodeReadTask;
TaskHandle_t xTcpWriteTask;
TaskHandle_t xTcpReadTask;
TaskHandle_t xTcpConnectSocket;
TaskHandle_t xLcdChangeTask;
TaskHandle_t xBuzzerTask;
TaskHandle_t xNeedleTimeTask      = NULL;
TaskHandle_t xOperatorMonitorTask = NULL;
TaskHandle_t xWifiReinitTask      = NULL;
static const char *TAG            = "Semaphore_mutex :";
SemaphoreHandle_t xNetworkMutex   = NULL;
SemaphoreHandle_t xSockets_Semaphor_M;
SemaphoreHandle_t xHawkBit_Semaphor_M;
SemaphoreHandle_t xInstantNodeWriteFunc_M;
SemaphoreHandle_t xI2cSemaphore;

static void Init_I2c_Lock(void *param)
{
    xNetworkMutex = xSemaphoreCreateMutex();

    if (xNetworkMutex == NULL)
    {
        ESP_LOGE(TAG, "MUTEX CREATE FAIL");
    }
    else
    {
        //CXX COMPILER
    }
}

void get_I2c_lock(void *param)
{
    while (1)
    {
        if (xSemaphoreTake(xNetworkMutex, (TickType_t)3) == pdTRUE)
        {
            ESP_LOGD(pcTaskGetName(0), "Acquire lock");
            break;
        }
        else
        {
            ESP_LOGD(pcTaskGetName(0), "not Acquired lock");
            vTaskDelay(3);
        }
    }
}

void return_I2c_lock(void *param)
{
    while (1)
    {
        if (xSemaphoreGive(xNetworkMutex) == pdTRUE)
        {
            ESP_LOGD(pcTaskGetName(0), "Returning lock");
            break;
        }
        else
        {
            ESP_LOGD(pcTaskGetName(0), "Not Returning lock");
            vTaskDelay(3);
        }
    }
}
void create_semaphore(void)
{
    Init_I2c_Lock(NULL);
    xSockets_Semaphor_M = xSemaphoreCreateMutex();
    if (!xSockets_Semaphor_M)
    {
        xSockets_Semaphor_M = xSemaphoreCreateMutex();
    }
    xHawkBit_Semaphor_M = xSemaphoreCreateMutex();
    if (!xHawkBit_Semaphor_M)
    {
        xHawkBit_Semaphor_M = xSemaphoreCreateMutex();
    }

    xInstantNodeWriteFunc_M = xSemaphoreCreateMutex();
    if (!xInstantNodeWriteFunc_M)
    {
        xInstantNodeWriteFunc_M = xSemaphoreCreateMutex();
    }
    xI2cSemaphore = xSemaphoreCreateMutex();
    if (!xI2cSemaphore)
    {
        xI2cSemaphore = xSemaphoreCreateMutex();
    }
}
//read write semaphore take and give functiom
void HawkBit_SemaphoreTake(void *param)
{
    while (1)
    {
        if (xSemaphoreTake(xHawkBit_Semaphor_M, (TickType_t)10) == pdTRUE)
        {
            ESP_LOGI(TAG, "Take Semaphore Read/Write");
            break;
        }
        ESP_LOGI(TAG, "Not getting key");
        vTaskDelay(100 / portTICK_PERIOD_MS);
    }
}
void HawkBit_SemaphoreGive(void *param)
{
    while (1)
    {
        if (xSemaphoreGive(xHawkBit_Semaphor_M) == pdTRUE)
        {
            ESP_LOGI(TAG, "Give key");
            break;
        }
        vTaskDelay(100 / portTICK_PERIOD_MS);
    }
}

// suspend tasks
void tcp_task_suspend(void)
{
    vTaskSuspend(xTcpWriteTask);
    vTaskSuspend(xTcpReadTask);
    vTaskDelete(xTcpConnectSocket);
}
// resume tasks
void tcp_task_resume(void)
{
    vTaskResume(xTcpWriteTask);
    vTaskResume(xTcpReadTask);
    vTaskResume(xTcpConnectSocket);
}

// suspend tasks
void node_task_suspend(void)
{
    vTaskSuspend(xNodeWriteTask);
    vTaskSuspend(xNodeReadTask);
}
// resume tasks
void node_task_resume(void)
{
    vTaskResume(xNodeWriteTask);
    vTaskResume(xNodeReadTask);
}
