#include "main.h"
#include "Hawkbit.h"
#include "fram/fram.h"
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
#include "driver/gpio.h"
#include "wi_fi/wi_fi.h"

// #define BUTTON_GPIO GPIO_NUM_5  // Push button connected to GPIO15 for old sk
#define BUTTON_GPIO GPIO_NUM_14  // Push button connected to GPIO14
static const char *TAG = "MAIN";
#define MEMORY_DEBUG
device_data_t device_data;
/**
 * @brief Set the default value of device data object
 * 
 * @param this_dev structure pointer for set
 */
void set_default_value_of_device_data(device_data_t *this_dev);
/**
 * @brief To Store Keys and Values in Non Volatile Memory
 * 
 * @param this_dev structure variable
 */
void static read_device_data_from_permanent_storage(device_data_t *this_dev);
static inline void uid5_to_dec10(const uint8_t uid[5], char out[11])
{
    for (int i = 0; i < 5; i++)
    {
        // write exactly 2 chars, no risk of truncation
        sprintf(&out[i * 2], "%02d", uid[i]);
    }
    out[10] = '\0';  // final null terminate
}

void app_main()
{
    // Configure button pin GPIO_PULLUP_DISABLE
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << BUTTON_GPIO),  // Select GPIO
        .mode         = GPIO_MODE_INPUT,        // Input mode
      .pull_up_en   = GPIO_PULLUP_ENABLE,     // Enable internal pull-up
       // .pull_up_en   = GPIO_PULLUP_DISABLE,     // Enable internal pull-up
        .pull_down_en = GPIO_PULLDOWN_DISABLE,  // Disable pull-down
        .intr_type    = GPIO_INTR_DISABLE       // No interrupt (polling)
    };
    gpio_config(&io_conf);
    device_data.is_access_token_received = false;
    // Set the log level for serial port printing.
    esp_log_level_set("*", ESP_LOG_ERROR);
    esp_log_level_set("*", ESP_LOG_INFO);
    // esp_log_level_set("*", ESP_LOG_DEBUG);
    set_default_value_of_device_data(&device_data);
    read_device_data_from_permanent_storage(&device_data);
    create_queues();
    create_semaphore();
    module_start();  // RTOS functions being initialized
    get_wifi_mac();
    GetEnergyValue(&device_data.energy_parameter.power);
    ESP_LOGI(TAG, "Read from FRAM no. of tries: %f", device_data.energy_parameter.power);
    GetNeedleTime(&device_data.energy_parameter.volts);
    ESP_LOGI(TAG, "Read from FRAM delay SOC: %f", device_data.energy_parameter.volts);
    //////////////////////////////////////////////////////////
    // Global struct
    uint8_t crUID[5] = {0};

    // 1. Read 5-byte UID from FRAM
    GetCRCardUID(crUID);

    // 2. Save into global variable (credentials.cr_card)
    memcpy(device_data.credentials.cr_card, crUID, sizeof(device_data.credentials.cr_card));

    // 3. (Optional) Debug print in decimal string
    char crUID_str[11] = {0};
    uid5_to_dec10(crUID, crUID_str);
    ESP_LOGI(TAG, "Loaded CR-Card UID from FRAM (decimal): %s", crUID_str);


    //////////////////////////////////////////////////////////


    if (device_data.isProgrammerDev)
    {
        // Device is detected as smartknit programmer
        ESP_LOGI(TAG, "===OPTIMAN PROGRAMMER DEVICE===");
        programmer_main();
    }
    else
    {
        // Device is detected as smartknit node
        ESP_LOGI(TAG, "===OPTIMAN NODE DEVICE===");
        network_start();
    }
    get_wifi_mac();
    if (device_data.is_wifi_connected)
    {
    HawkbitStart();
    }
    ///////////////////////////////////////////////////reset FRAM///////////////////////////////
    //             fram_config.read_pointer  = 0;
    //         fram_config.write_pointer = 0;
    //         fram_config.pending_event = 0;
    // PerformNvsFramParameter(true);
    ///////////////////////////////////////////////////////////////////////////////////////////////
    ;

    while (1)
    {
        if (device_data.isProgrammerDev == false && device_data.is_wifi_connected)
        {
            if (!device_data.is_access_token_received)
            {
                if (xSemaphoreTake(xInstantNodeWriteFunc_M, portMAX_DELAY))
                {
                    instant_node_write_task(kSessionToken);
                    xSemaphoreGive(xInstantNodeWriteFunc_M);
                }
            }
            vTaskDelay(5000 / portTICK_RATE_MS);
        }
        int button_state = gpio_get_level(BUTTON_GPIO);
        if (button_state == 0)
        {
            xTaskNotifyGive(xBuzzerTask);  // set buzzer on card scan
            start_softap_mode();
        }

#ifdef MEMORY_DEBUG
        device_data.free_heap = esp_get_free_heap_size();
#endif

        vTaskDelay(1000 / portTICK_RATE_MS);
    }
}
void set_default_value_of_device_data(device_data_t *this_dev)
{
    static bool is_initialized = false;
    if (is_initialized)
    {
        return;
    }

    this_dev->counter                               = 0;
    this_dev->heart_beat_task_time                  = 5;  //5 seconds default heartbeat Task Time
    this_dev->login_status                          = LOGOUT_STATUS;
    this_dev->process_status                        = NO_PROCESS;
    this_dev->led_buzz_flag                         = NONE_FLAG;
    this_dev->card_data.card_type                   = INVALID_CARD;
    this_dev->is_access_token_received              = false;
    this_dev->just_woke_up_logout                   = true;
    this_dev->just_woke_up_process_out              = true;
    this_dev->operation_mode_screen                 = USER_SCREEN;
    this_dev->rgb_led_flag                          = READY_TO_SCAN;
    this_dev->lcd_msg_flag                          = MSG_NONE;
    this_dev->lcd_data.lcdBrightness                = 70;
    this_dev->lcd_data.onOffCtrlDevice              = 1;
    this_dev->api_resp                              = 0;
    this_dev->is_wifi_connected                     = false;
    this_dev->is_internet_available                 = false;
    this_dev->is_socket_connected                   = false;
    this_dev->lcd_data.lcd_halt_flag                = false;
    this_dev->is_Online                             = true;
    this_dev->is_rgb_parameter_set_required         = 1;
    this_dev->is_buzzer_parameter_set_required      = 1;
    this_dev->energy_parameter.is_hlw_connected     = false;
    this_dev->energy_parameter.is_reading_available = false;
    this_dev->is_time_fetched_from_server           = false;
    this_dev->is_wifi_reinit_required               = false;
    this_dev->is_api_respoce_waiting                =false;
    this_dev->energy_parameter.power                = 5.0;
    this_dev->energy_parameter.current              = 500.0;
    this_dev->energy_parameter.volts                = 0.0;
    this_dev->energy_parameter.average_power        = 0.0;
    this_dev->energy_parameter.average_current      = 0.0;
    device_data.energy_parameter.active_needle_time = 0.0;
    this_dev->energy_parameter.total_energy_kwh     = 0.0;
    this_dev->energy_parameter.initial_current      = 2.0;
    this_dev->energy_parameter.maximum_current      = 7.0;
    this_dev->unix_time                             = 0;
    this_dev->unix_history_time                     = 0;
    this_dev->isProgrammerDev                       = 0;  // initializing variable
    this_dev->operator_non_activity_time            = 720;
    memset(this_dev->access_token, 0, ACCESS_TOKEN_SIZE);
    memset(this_dev->credentials.firmware_version, 0, strlen(this_dev->credentials.firmware_version));
    memset(this_dev->credentials.server_ip, 0, strlen(this_dev->credentials.server_ip));
    memset(this_dev->credentials.wifi_ssid, 0, strlen(this_dev->credentials.wifi_ssid));
    memset(this_dev->credentials.wifi_password, 0, strlen(this_dev->credentials.wifi_password));
    memset(this_dev->credentials.cr_card, 0, sizeof(this_dev->credentials.cr_card));  // <-- added
    memset(this_dev->lcd_data.machineId, 0, strlen(this_dev->lcd_data.machineId));
    memset(this_dev->energy_parameter.total_active_needle, 0, strlen(this_dev->energy_parameter.total_active_needle));
    memset(this_dev->card_data.currLoginCard, 0, CARD_ID_SIZE);
    memset(this_dev->card_data.currProcessCard, 0, CARD_ID_SIZE);
    memset(this_dev->card_data.currUnitCard, 0, CARD_ID_SIZE);
    memset(this_dev->card_data.currScannedCard, 0, CARD_ID_SIZE);

    esp_wifi_get_mac(ESP_IF_WIFI_STA, this_dev->deviceUId);
    this_dev->free_heap = 0;
    is_initialized      = true;
}

void read_device_data_from_permanent_storage(device_data_t *this_dev)
{
    nvs_init();
    //  read_programmer_status_from_nvs(&this_dev->isProgrammerDev);
}