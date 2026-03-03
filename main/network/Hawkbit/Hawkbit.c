// Standard Library
#include "stdbool.h"
#include "stdlib.h"
#include "string.h"
// IDF Library
#include "esp_https_ota.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "mesh/node_dev_write_bts.h"
#include "semaphore_mutex.h"
//
#include "Hawkbit.h"
#include "HawkbitHtpp.h"
#include "HawkbitJson.h"

static const char *TAG = "HAWKBIT";

TaskHandle_t xHawkbitTask;

/**
 * @brief Hawkbit Configration Parameter
 *
 */

static void HawkbitTask(void *pvParameters);

static void HawkbitTask(void *pvParameters)
{

    int hawkbit_flag = 0;
    vTaskDelay(10000 / portTICK_PERIOD_MS);

    while (1)
    {
        LogInHawkbit();

        if (GetSecurityToken())
        {

            memset(hawkbit.hawkbit_url, 0, HAWKBIT_URL_SIZE);
            sprintf(hawkbit.hawkbit_url, "%s%s%s%s%s%s",
                    "http://", CONFIG_HAWKBIT_SERVER_PATH,
                    "/", CONFIG_HAWKBIT_TENANTS,
                    "/controller/v1/", mac2string(device_data.deviceUId));

            ESP_LOGI(TAG, "HAWKBIT URL:%s", hawkbit.hawkbit_url);

#ifdef HAWKBIT_AUTHENTICATION

            memset(hawkbit.hawkbit_authentication, 0, HAWKBIT_AUTHENTICATIN_TOKEN_SIZE);
            sprintf(hawkbit.hawkbit_authentication, "%s%s%s",
                    CONFIG_SECURITY_TOKEN_TYPE, " ",
                    hawkbit.security_token);

            ESP_LOGI(TAG, "HAWKBIT AUTHENTICATION:%s", hawkbit.hawkbit_authentication);

#endif

            while (1)
            {
                hawkbit_flag = HawkbitPolling();
                if (hawkbit_flag == 2)
                {
                    break;
                }

                if (hawkbit_flag)
                {
                    vTaskSuspend(xWifiReinitTask);
                    vTaskSuspend(xTcpWriteTask);
                    ESP_LOGI(TAG,"going to suspend wifi reinit task...");
                    GetBaseDeployment();
                    GetDeploymentLink();
                    if (esp_ota(hawkbit.artifact_link))
                    {
                        ESP_LOGI(TAG, "FILE DOWNLOADED SUCEESFULLY GOING TO SEND FEED BACK");
                        SendFeedBack();
                        ESP_LOGI(TAG, "ESP GOING TO RESTART AFTER 3s");
                        esp_restart();
                    }
                    else
                    {
                        ESP_LOGI(TAG, "FIRMWARE DOWNLOAD FAIL TRYING AGIAN AFTER A WHILE");
                    }
                }
                else
                {
                    ESP_LOGI(TAG, "GOING TO GET SLEEP TIME");
                    hawkbit.hawkbit_sleep_time = GetSleepTime();
                    ESP_LOGI(TAG, "SLEEP_TIME:%d ms", hawkbit.hawkbit_sleep_time);
                    vTaskDelay(hawkbit.hawkbit_sleep_time / portTICK_PERIOD_MS);
                }
            }
        }
        else
        {
            ESP_LOGI(TAG, "CONTROLLER IS NOT RESGISTERED ON HAWKBIT");
            vTaskDelay(HAWKBIT_Time_Delay / portTICK_PERIOD_MS);
        }
    }
}
// FIXME Add function documentation
void HawkbitStart()
{
    xTaskCreate(&HawkbitTask, "HawkbitTask", 1042 * 10, NULL, 5, &xHawkbitTask);
}
