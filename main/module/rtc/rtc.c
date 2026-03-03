#include "Hawkbit.h"
#include "fram/fram.h"
#include "main.h"
#include "mesh/mesh_definitions.h"
#include "mesh/node_dev_write_bts.h"
#include "module.h"
#include "module_definitions.h"
#include "network/mesh/node_dev_write.h"
#include "network/network.h"
#include "network/network_definitions.h"
#include "nvs_storage.h"
#include "programmer_main.h"
#include "queues.h"
#include "sdkconfig.h"
#include "semaphore_mutex.h"
#include "tcp/tcp_definitions.h"

#include "esp_sntp.h"
#include "rtc/pcf8563.h"
#include "rtc/rtc.h"
#include <time.h>
#include "esp_log.h"

void log_epoch_time_local(uint64_t epoch);

// bool is_time_sync = false;
// i2c_dev_t rtc_dev;
// struct tm rtcinfo;
static const char *TAG = "RTC.c";


void log_epoch_time_local(uint64_t epoch);
// static bool rtc_is_plugged();
// static void log_unix_time_info();
// static void log_task_delete_info();
// static void handle_wrong_time();
// static void rtc_set_time_and_sync();
// void time_sync_notification_cb(struct timeval *tv)
// {
//     ESP_LOGI(TAG, "Notification of a time synchronization event");
// }
// static void initialize_sntp(void)
// {
//     ESP_LOGI(TAG, "Initializing SNTP");
//     sntp_setservername(0, "pool.ntp.org");
//     sntp_set_time_sync_notification_cb(time_sync_notification_cb);
//     sntp_init();
// }
// static bool obtain_time(void)
// {
//     initialize_sntp();
//     // wait for time to be set
//     int retry             = 0;
//     const int retry_count = 10;
//     while (sntp_get_sync_status() == SNTP_SYNC_STATUS_RESET && ++retry < retry_count)
//     {
//         ESP_LOGI(TAG, "Waiting for system time to be set... (%d/%d)", retry, retry_count);
//         vTaskDelay(2000 / portTICK_PERIOD_MS);
//     }
//     if (retry == retry_count)
//         return false;
//     return true;
// }
// void setClock(void *pvParameters)
// {
// // obtain time over NTP
// #ifdef ENABLE_SNTP_SYNC_TIME
//     ESP_LOGI(TAG, "Connecting to WiFi and getting time over NTP.");
//     while (1)
//     {
//         if (obtain_time() == true)
//         {
//             break;
//         }
//         ESP_LOGE(TAG, "Fail to getting time over NTP.");
//         vTaskDelay(10);
//     }
// #endif
//     time_t now;
//     struct tm timeinfo;
//     time(&now);
//     localtime_r(&now, &timeinfo);
//     struct tm time = {
//         .tm_year = timeinfo.tm_year + 1900,
//         .tm_mon  = timeinfo.tm_mon,  // 0-based
//         .tm_mday = timeinfo.tm_mday,
//         .tm_hour = timeinfo.tm_hour,
//         .tm_min  = timeinfo.tm_min,
//         .tm_sec  = timeinfo.tm_sec};
//     if (pcf8563_set_time(&rtc_dev, &time) != ESP_OK)
//     {
//         while (1)
//         {
//             ESP_LOGE(pcTaskGetName(0), "Could not set time.");
//             vTaskDelay(10);
//         }
//     }
// }
// void pcf85063_rtc_init()
// {
//     rtc_dev.port = 0;
//     rtc_dev.addr = PCF8563_ADDR;
// }
// bool rtc_get_time(uint64_t *time)
// {
//     get_I2c_lock(NULL);
//     pcf8563_get_time(&rtc_dev, &rtcinfo);
//     rtcinfo.tm_year -= 1900;
//     time_t unixTime = mktime(&rtcinfo);
//     if (unixTime < 0)
//     {
//         *time = (uint64_t)unixTime;
//         return_I2c_lock(NULL);
//         return false;
//     }
//     else
//     {
//         *time = (uint64_t)unixTime;
//         return_I2c_lock(NULL);
//         return true;
//     }
//     return_I2c_lock(NULL);
//     return false;
// }
// void rtc_set_time()
// {
//     get_I2c_lock(NULL);
//     setClock(NULL);
//     return_I2c_lock(NULL);
// }
// static bool rtc_is_plugged()
// {
//     get_I2c_lock(NULL);
//     if (pcf8563_get_time(&rtc_dev, &rtcinfo) == ESP_OK)
//     {
//         return_I2c_lock(NULL);
//         return true;
//     }
//     return_I2c_lock(NULL);
//     return false;
// }
void setting_system_time_from_server(uint64_t unix_time_s, uint64_t unix_time_us)
{
    struct timeval tv = {
        .tv_sec  = unix_time_s,
        .tv_usec = unix_time_us % 1000000};

    settimeofday(&tv, NULL);  // Direct, clear, safe
}


time_t get_epoch_time(void)
{
    time_t now;
    time(&now);  // Reads internal RTC directly
    return now;  // Epoch (UTC)
}


// static void log_unix_time_info()
// {
//     ESP_LOGI(TAG, "The value of Unix time is: %lld", device_data.unix_time);
// }

// static void log_task_delete_info()
// {
//     ESP_LOGI(TAG, "Task Delete");
// }

// static void handle_wrong_time()
// {
//     ESP_LOGE(pcTaskGetName(0), "Wrong Time");
//     device_data.unix_time = 0;
// }

// static void rtc_set_time_and_sync()
// {
//     rtc_set_time();
//     ESP_LOGI(TAG, "Task Delete");
//     is_time_sync = true;
// }

// static void RtcTask(void *param)
// {
//     const TickType_t delay_ms = RTC_TASK_TIME_DELAY / portTICK_PERIOD_MS;

//     while (1)
//     {
//         if (rtc_is_plugged() && is_time_sync)
//         {
//             if (rtc_get_time(&device_data.unix_time))
//             {
//                 if (device_data.unix_time > CURRENT_TIME_UNIX)
//                 {
//                     log_unix_time_info();
//                 }
//                 else
//                 {
//                     handle_wrong_time();
//                 }
//                 if (device_data.is_time_fetched_from_server && tcp.b_server_cnx_status)
//                 {
//                     rtc_set_time_and_sync();
//                 }
//             }
//             else
//             {
//                 handle_wrong_time();
//             }
//         }
//         else
//         {
//             ESP_LOGE(TAG, "No RTC Present");
//             handle_wrong_time();
//         }

//         vTaskDelay(delay_ms);
//     }

//     vTaskDelete(NULL);
// }
static void Internal_rtc_task(void *param)
{
    const TickType_t delay_ms = RTC_TASK_TIME_DELAY / portTICK_PERIOD_MS;

    while (1)
    {
        uint64_t epoch_time = get_epoch_time();

        ESP_LOGW(TAG, "time now is %lld sec", (long long)epoch_time);

        log_epoch_time_local(epoch_time);

        device_data.unix_time = epoch_time;

        vTaskDelay(delay_ms);
    }

    vTaskDelete(NULL);
}

void log_epoch_time_local(uint64_t epoch)
{
    time_t t = (time_t)epoch;
    struct tm tm_time;

    localtime_r(&t, &tm_time);

    ESP_LOGW(TAG,
             "Local Time: %04d-%02d-%02d %02d:%02d:%02d",
             tm_time.tm_year + 1900,
             tm_time.tm_mon + 1,
             tm_time.tm_mday,
             tm_time.tm_hour,
             tm_time.tm_min,
             tm_time.tm_sec);
}

// static void rtc_time_sync_task()
// {
//     const TickType_t delay_ms = RTC_SYNC_TIME_DELAY / portTICK_PERIOD_MS;
//     bool isTimePositive       = false;
//     while (1)
//     {
//         if (rtc_is_plugged())
//         {
//             isTimePositive = rtc_get_time(&device_data.unix_time);
//             if (isTimePositive && (device_data.unix_time > CURRENT_TIME_UNIX))
//             {
//                 log_unix_time_info();
//                 struct timeval tv = {.tv_sec = device_data.unix_time, .tv_usec = 0};
//                 sntp_sync_time(&tv);
//                 if (!tcp.b_server_cnx_status)
//                 {
//                     ESP_LOGW(TAG, "The connection is not established with the server, so time is not synced with the server");
//                     rtc_set_time_and_sync();
//                     break;
//                 }
//             }
//             if (device_data.is_time_fetched_from_server)
//             {
//                 rtc_set_time_and_sync();
//                 break;
//             }
//             else
//             {
//                 handle_wrong_time();
//             }
//         }
//         else
//         {
//             handle_wrong_time();
//             is_time_sync = false;
//         }
//         vTaskDelay(delay_ms);
//     }

//     vTaskDelete(NULL);
// }
void rtc_task()
{
    // pcf85063_rtc_init();
    // xTaskCreatePinnedToCore(rtc_time_sync_task, "rtc_time_sync_task", configMINIMAL_STACK_SIZE * 4,
    //                         NULL, (CONFIG_TASK_DEFAULT_PRIORITY - 1), NULL, 1);
    // xTaskCreatePinnedToCore(RtcTask, "RtcTask", configMINIMAL_STACK_SIZE * 4,
    //                         NULL, (CONFIG_TASK_DEFAULT_PRIORITY - 1), NULL, 1);
    xTaskCreatePinnedToCore(Internal_rtc_task, "RtcTask", configMINIMAL_STACK_SIZE * 4,
                            NULL, (CONFIG_TASK_DEFAULT_PRIORITY - 5), NULL, 1);
}