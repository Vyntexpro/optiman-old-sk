/**
 * @file RGB_LED.c
 * @author your name (you@domain.com)
 * @brief 
 * @version 0.1
 * @date 2023-08-03
 * 
 * @copyright Copyright (c) 2023
 * 
 */
#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>

#include "driver/rmt.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/projdefs.h"
#include "freertos/task.h"

#include "led_strip.h"
#include "main.h"
#include "queues.h"
#include "rgb_led/rgb_led.h"
#include "sdkconfig.h"
#include "tcp/tcp_connect_socket.h"
#include "tcp/tcp_definitions.h"
static const char *TAG      = "RGB LED TASK";
uint8_t rgbIndicator        = 0;
static bool is_system_setup = false;
static int64_t startTime    = 0;

led_strip_t *strip;
rgb_data_t rgb_scheme[TOTAL_COLOR] = {
    {255, 255, 255},  // WHITE
    {255, 0, 0},      // RED
    {0, 255, 0},      // GREE
    {0, 0, 255},      // BLUE
    {242, 252, 38},   // YELLOW
    {60, 100, 100},   // NONE
    {252, 134, 38}};  // ORANGE
LEDConfig_t LEDConfig = {
    .color = {
        {0, 255, 0},     // STATUS_LED_SUCCESS
        {255, 0, 0},     // STATUS_LED_FAILURE
        {0, 0, 255},     // STATUS_LED_NORMAL
        {0, 208, 132},   // USER_LOGIN_LED
        {255, 0, 0},     // USER_LOGOUT_LED
        {0, 255, 0},     // NETWORK_AVAILIBLE_LED
        {255, 0, 0},     // NETWORK_UNAVAILIBLE_LED
        {240, 236, 13},  // NETWORK_OFFLINE_LED
        {0, 0, 0},       // NONE
        {252, 207, 3},   // Programmer
    },
    .blinking_param = {{2, 100}, {2, 1000}, {0, 0}},
    .brightness     = 25,
};

/**
 * @brief Set RGB color 
 * 
 * @param status Status code
 * @param led_number LED Pin Number 
 */
void rgb_set_color(rgb_color_status_t status, uint8_t led_number)
{
    uint8_t red   = LEDConfig.color[status].r;
    uint8_t green = LEDConfig.color[status].g;
    uint8_t blue  = LEDConfig.color[status].b;
    //* Adjust brightness as needed (0-100)
    red   = (red * LEDConfig.brightness) / 100;
    green = (green * LEDConfig.brightness) / 100;
    blue  = (blue * LEDConfig.brightness) / 100;
    ESP_ERROR_CHECK(strip->set_pixel(strip, led_number, red, green, blue));
}

/**
 * @brief Blink LED for different success and 
 * 
 * @param status 
 */
static void blink_led(rgb_color_status_t status)
{
    for (uint8_t freq = 0; freq < LEDConfig.blinking_param[status].frequency; freq++)
    {
        rgb_set_color(status, STATUS_INDICATION);
        ESP_ERROR_CHECK(strip->refresh(strip, 100));
        vTaskDelay(pdMS_TO_TICKS(LEDConfig.blinking_param[status].duration));
        rgb_set_color(NONE, STATUS_INDICATION);
        ESP_ERROR_CHECK(strip->refresh(strip, 100));
        vTaskDelay(pdMS_TO_TICKS(LEDConfig.blinking_param[status].duration));
    }
}
// static void blink_led_pw(rgb_color_status_t status)
// {
//     for (uint8_t freq = 0; freq < LEDConfig.blinking_param[status].frequency; freq++)
//     {
//         // rgb_set_color(status, USER_LOGIN_INDICATION);
//         // ESP_ERROR_CHECK(strip->refresh(strip, 100));
//         // vTaskDelay(pdMS_TO_TICKS(LEDConfig.blinking_param[status].duration));
//         rgb_set_color(NONE, STATUS_INDICATION);
//         ESP_ERROR_CHECK(strip->refresh(strip, 100));
//         vTaskDelay(pdMS_TO_TICKS(LEDConfig.blinking_param[status].duration));
//     }
// }
static void handle_user_mode()
{
    if (device_data.login_status == LOGIN_STATUS)
    {
        rgb_set_color(USER_LOGIN_LED, USER_LOGIN_INDICATION);
    }
    else
    {
        rgb_set_color(USER_LOGOUT_LED, USER_LOGIN_INDICATION);
    }
}
void handle_connection_lost()
{
    int64_t elapsedTime = (esp_timer_get_time() - startTime) / 1000;
    ESP_LOGW(TAG, "Waiting state. Elapsed time: %lld ms", elapsedTime * 1000);

    if (elapsedTime >= (10000 * 2))
    {
        ESP_LOGW(TAG, "30s has been passed");
        // Set the LED to indicate network unavailability
        rgb_set_color(NETWORK_UNAVAILABLE_LED, NETWORK_INDICATION);
        //rgb_set_color(STATUS_LED_FAILURE, STATUS_INDICATION);
        is_system_setup = false;
    }
}
static void handle_network_status()
{

    if (device_data.is_wifi_connected && device_data.is_socket_connected && device_data.is_access_token_received)
    {

        rgb_set_color(NETWORK_AVAILABLE_LED, NETWORK_INDICATION);
    }

    // is_system_setup = true;
    // startTime       = 0;
    //rgb_set_color(NETWORK_AVAILABLE_LED, NETWORK_INDICATION);
    switch (device_data.rgb_led_flag)
    {
        case SUCCESSFUL_SCAN_FLAG:
            blink_led(STATUS_LED_SUCCESS);
            device_data.rgb_led_flag = STATUS_LED_NORMAL;
            break;
        case ERROR_SCAN_FLAG:
            blink_led(STATUS_LED_FAILURE);
            device_data.rgb_led_flag = STATUS_LED_NORMAL;
            break;
        case READY_TO_SCAN:
            rgb_set_color(STATUS_LED_NORMAL, STATUS_INDICATION);
            break;
        case JUST_SCAN_CARD:
            blink_led(STATUS_LED_SUCCESS);
            device_data.rgb_led_flag = STATUS_LED_NORMAL;
            break;
        case SAVED_IN_FRAM:
            blink_led(STATUS_LED_SUCCESS);
            blink_led(STATUS_LED_SUCCESS);
            device_data.rgb_led_flag = STATUS_LED_NORMAL;
            break;
        default:
            rgb_set_color(STATUS_LED_NORMAL, STATUS_INDICATION);
            break;
    }

    // if (is_system_setup)
    // {
    //     // ESP_LOGW(TAG, "System enter into the waiting state");
    //     // if (startTime == 0)
    //     // {
    //     //     startTime = esp_timer_get_time();  // Initialize start time
    //     // }
    //     // handle_connection_lost();
    //     ESP_LOGD(TAG, "Offline mode is enabled");
    //     rgb_set_color(NETWORK_OFFLINE_LED, NETWORK_INDICATION);
    //     rgb_set_color(STATUS_LED_NORMAL, STATUS_INDICATION);
    // }
    // else
    // {
    //     // ESP_LOGD(TAG, "System does not enter into the waiting state");
    //     // rgb_set_color(NETWORK_UNAVAILABLE_LED, NETWORK_INDICATION);
    //     // rgb_set_color(STATUS_LED_FAILURE, STATUS_INDICATION);


    // }
    if (device_data.is_wifi_connected && !device_data.is_socket_connected)
    {
        rgb_set_color(NETWORK_OFFLINE_LED, NETWORK_INDICATION);
    }
    if (!device_data.is_wifi_connected)
    {
        rgb_set_color(NETWORK_UNAVAILABLE_LED, NETWORK_INDICATION);
    }
}

static void handle_programmer_mode()
{
    for (uint8_t pattern = 0; pattern < 3; pattern++)
    {
        rgb_set_color(PROGRAMMER, pattern);
        ESP_ERROR_CHECK(strip->refresh(strip, 100));
        vTaskDelay(100);
    }
    // Turn off all LEDs at the end
    rgb_set_color(PROGRAMMER, 0);  // Assuming 0 means turning off the LED
    ESP_ERROR_CHECK(strip->refresh(strip, 100));
}

static void update_rgb_led()
{
    if (device_data.isProgrammerDev)
    {
        handle_programmer_mode();
    }
    else
    {
        if (device_data.rgb_led_flag == TRIP_ERROR_FLAG)
        {
            while (1)
            {
                rgb_set_color(1, STATUS_INDICATION);
                rgb_set_color(1, USER_LOGIN_INDICATION);
                rgb_set_color(1, NETWORK_INDICATION);
                ESP_ERROR_CHECK(strip->refresh(strip, 100));
                vTaskDelay(pdMS_TO_TICKS(500));
            }
        }
        else
        {
            handle_user_mode();
            handle_network_status();

            ESP_ERROR_CHECK(strip->refresh(strip, 100));
        }
    }
}

static void rgb_task(void *param)
{
    rgb_set_color(STATUS_LED_NORMAL, STATUS_INDICATION);
    while (1)
    {
        update_rgb_led();
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
static void init_rgb(void)
{

    rmt_config_t config = RMT_DEFAULT_CONFIG_TX(RGB_PIN, RMT_TX_CHANNEL);
    // set counter clock to 40MHz
    config.clk_div = 2;

    ESP_ERROR_CHECK(rmt_config(&config));
    ESP_ERROR_CHECK(rmt_driver_install(config.channel, 0, 0));

    // install ws2812 driver
    led_strip_config_t strip_config = LED_STRIP_DEFAULT_CONFIG(3, (led_strip_dev_t)config.channel);
    strip                           = led_strip_new_rmt_ws2812(&strip_config);
    if (!strip)
    {
        ESP_LOGE(TAG, "install WS2812 driver failed");
    }
}
void rgb_led_init(void)
{
    init_rgb();
    if (strip)
    {
        xTaskCreatePinnedToCore(rgb_task, "rgb_task", 1024 * 5, NULL, 3, NULL, 1);
    }
}
