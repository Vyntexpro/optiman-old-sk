/*
This module has no freeRTOS Task of its own. It is utilized in led_task in led.c and led_bts.c files as sequential functions
*/
#include "buzzer/buzzer.h"
#include "buzzer/buzzer_bts.h"
#include "queues.h"
#include "main.h"
#include "semaphore_mutex.h"
static const char *TAG = "Buzzer Task:";
buzzer_param_t buzzerParamConfig[BUZZER_STATUS] =
    {
        {250, 5},
        {250, 10},
        {0, 0},
        {80, 2},
        {60, 4}};
static void buzzer_on(void)
{
    ESP_ERROR_CHECK(ledc_set_duty(LEDC_MODE, LEDC_CHANNEL, LEDC_DUTY));
    ESP_ERROR_CHECK(ledc_update_duty(LEDC_MODE, LEDC_CHANNEL));
}
static void buzzer_stop(void)
{
    ledc_stop(LEDC_MODE, LEDC_CHANNEL, 0x00);
}
/**
 * @brief   This function will perform blink on failure or success card scan 
 * 
 * @param status Failure status or Success status 
 */
static void buzzer_pattern(buzzer_status_t status);

/**
 * @brief buzzer_task receive value from the Queue and on buzzer for 400ms and then off buzzer 
 * @param arg void argument
 */
static void buzzer_task(void *arg);

static void buzzer_pattern(buzzer_status_t status)
{
    for (uint8_t freq = 0; freq < buzzerParamConfig[status].buzzerFrequency; freq++)
    {
        buzzer_on();
        vTaskDelay(buzzerParamConfig[status].buzzerDuration / portTICK_PERIOD_MS);
        buzzer_stop();
        vTaskDelay(buzzerParamConfig[status].buzzerDuration / portTICK_PERIOD_MS);
    }
}
static void buzzer_task(void *arg)
{
    while (1)
    {
        ESP_LOGI(TAG, "Buzzer Task Running");
        // if (xQueueReceive(Q_buzzer, &buzzer_flag, portMAX_DELAY) != pdPASS)
        if (ulTaskNotifyTake(pdTRUE, portMAX_DELAY))
        {
            if (device_data.rgb_led_flag == SUCCESSFUL_SCAN_FLAG)
            {
                buzzer_pattern(SUCCESS_BUZZER);
            }
            else if (device_data.rgb_led_flag == ERROR_SCAN_FLAG)
            {
                buzzer_pattern(FAILURE_BUZZER);
            }
            else if (device_data.rgb_led_flag == TRIP_ERROR_FLAG)
            {
                while (1)
                {
                    buzzer_on();
                    vTaskDelay(1000 / portTICK_PERIOD_MS);
                    buzzer_stop();
                    vTaskDelay(1000 / portTICK_PERIOD_MS);
                }
            }
            else if (device_data.rgb_led_flag == JUST_SCAN_CARD)
            {
                buzzer_pattern(JUST_SCAN_BUZZER);
            }
            else if (device_data.rgb_led_flag == SAVED_IN_FRAM)
            {
                buzzer_pattern(SAVED_IN_FRAM_BUZZER);
            }
            else
            {
                buzzer_on();
                vTaskDelay(500 / portTICK_PERIOD_MS);
                buzzer_stop();
            }
        }
        else
        {
            vTaskDelay(10 / portTICK_PERIOD_MS);
        }
    }
}

void buzzer_init(void *arg)
{
    // Prepare and then apply the LEDC PWM timer configuration
    ledc_timer_config_t ledc_timer = {
        .speed_mode      = LEDC_MODE,
        .timer_num       = LEDC_TIMER,
        .duty_resolution = LEDC_DUTY_RES,
        .freq_hz         = LEDC_FREQUENCY,  // Set output frequency at 5 kHz
        .clk_cfg         = LEDC_AUTO_CLK};
    ESP_ERROR_CHECK(ledc_timer_config(&ledc_timer));

    // Prepare and then apply the LEDC PWM channel configuration
    ledc_channel_config_t ledc_channel = {
        .speed_mode = LEDC_MODE,
        .channel    = LEDC_CHANNEL,
        .timer_sel  = LEDC_TIMER,
        .intr_type  = LEDC_INTR_DISABLE,
        .gpio_num   = LEDC_OUTPUT_IO,
        .duty       = 0,  // Set duty to 0%
        .hpoint     = 0};
    ESP_ERROR_CHECK(ledc_channel_config(&ledc_channel));
    xTaskCreatePinnedToCore(buzzer_task, "buzzer_task", BUZZER_STACK_SIZE,
                            NULL, (CONFIG_TASK_DEFAULT_PRIORITY - 3), &xBuzzerTask, 1);
}