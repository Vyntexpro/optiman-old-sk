#include "led/led.h"
#include "esp_log.h"
#include "main.h"
#include "mesh/mesh_definitions.h"
#include "module/module_definitions.h"
#include "queues.h"
#include "tcp/tcp_connect_socket.h"
#include "tcp/tcp_definitions.h"
static const char *TAG = "LED";
/**
 * @brief Initializes the GPIO PiN
 * 
 */
static void led_gpio_init(void);
/**
 * @brief set the LED sequence for respective scanned card
 * 
 * @param arg 
 */
static void led_task(void *arg);
/**
 * @brief Set the wifi led ON 
 * 
 * @param state State of LED
 */
static void set_wifi_led(bool state);
/**
 * @brief Set the login led object
 * 
 * @param state State of LED
 */
static void set_login_led(bool state);

static void set_wifi_led(bool state)
{
    gpio_set_level(WIFI_INDICATION_LED_PIN, state);
}

static void set_login_led(bool state)
{
    gpio_set_level(USER_LOGIN_LED_PIN, state);
}
static void led_task(void *arg)
{
    ESP_LOGI(TAG, "LED Task started");
    while (1)
    {
        if (device_data.login_status == LOGIN_STATUS)
        {
            set_login_led(OFF);
        }
        else
        {
            set_login_led(ON);
        }
        if (device_data.is_wifi_connected && device_data.is_socket_connected)
        {
            if ((device_data.rgb_led_flag != DEVICE_UNREGISTERED_FLAG) || (device_data.rgb_led_flag != DEVICE_UNASSIGNED_FLAG))
            {
                set_wifi_led(OFF);
            }
            else
            {
                set_wifi_led(ON);
            }
        }
        else
        {
            set_wifi_led(ON);
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

static void led_gpio_init(void)
{
    // rgb gpio select
    gpio_pad_select_gpio(WIFI_INDICATION_LED_PIN);
    gpio_pad_select_gpio(USER_LOGIN_LED_PIN);

    // rgb gpio set mode
    gpio_set_direction(WIFI_INDICATION_LED_PIN, GPIO_MODE_OUTPUT);
    gpio_set_direction(USER_LOGIN_LED_PIN, GPIO_MODE_OUTPUT);
    // rgb gpio set logic level
    set_wifi_led(ON);
    set_login_led(ON);
    vTaskDelay(pdMS_TO_TICKS(1000));
    set_wifi_led(OFF);
    set_login_led(OFF);
    //end GPIO init
}


void led_init()
{
    led_gpio_init();
    xTaskCreatePinnedToCore(led_task, "led_task", LED_TASK_STACK_SIZE,
                            NULL, (CONFIG_TASK_DEFAULT_PRIORITY - 1), NULL, 1);
}