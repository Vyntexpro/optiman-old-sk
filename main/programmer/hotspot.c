#include "esp_event.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include <string.h>


#include "data_store_nvs.h"
#include "hotspot.h"
#include "http_request.h"
#include "main.h"
#include "sdkconfig.h"


#define EXAMPLE_ESP_WIFI_SSID CONFIG_ROUTER_SSID
#define EXAMPLE_ESP_WIFI_PASS CONFIG_ROUTER_PASSWORD
#define ESP_WIFI_SSIDAP       "Smart Knit"
#define ESP_WIFI_PASSAP       "epteck@123"
#define ESP_WIFI_CHANNEL      1
#define MAX_STA_CONN          4

#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT      BIT1
#define ESP_MAXIMUM_RETRY  5

wifi_mode_t mode;
static EventGroupHandle_t s_wifi_event_group;

static const char *TAG = "wifi AP+STA";
bool start_scan        = false;
static int s_retry_num = 0;

/**
 * @brief Wifi_AP_STA() is a helper function to start AP + STA mode. Always call it after setting the mode to AP+STA in esp_wifi_set_mode()
 * @param None
 * @return None
 */
static void Wifi_AP_STA(void);
/**
 * @brief Wifi_AP() configures the AP mode. It local ip is 192.168.4.1
 * @param None
 * @return None
 */
static void Wifi_AP(void);
/**
 * @brief EventSTAConnected() handles the STA connected event. Changes mode from APSTA to STA
 * @param None
 * @return None
 */
static void EventSTAConnected()
{
    ESP_LOGI(TAG, "Connected");

    if (esp_wifi_get_mode(&mode) == ESP_OK)
    {
        if (mode == WIFI_MODE_APSTA)
        {
            ESP_LOGD(TAG, "Mode changed to STA");
            ESP_ERROR_CHECK(esp_wifi_stop());
            ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
            Wifi_STA();
            ESP_ERROR_CHECK(esp_wifi_start());
        }
    }
}
/**
 * @brief EventSTADisconnected() handles the STA disconnected event. Changes mode from STA to APSTA after few tries. Also
 * tries to reconnect to wifi
 * @param None
 * @return None
 */
static void EventSTADisconnected()
{
    if (s_retry_num == ESP_MAXIMUM_RETRY)
    {
        ESP_LOGE(TAG, "Mode changed to AP+STA");
        ESP_ERROR_CHECK(esp_wifi_stop());
        ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_APSTA));
        Wifi_AP_STA();
        ESP_ERROR_CHECK(esp_wifi_start());
        s_retry_num++;
        start_scan = true;
    }
    else
    {
        s_retry_num++;
        esp_wifi_connect();
    }
    ESP_LOGD(TAG, "connect to the AP fail");
}
/**
 * @brief EventAPSTAConnected() handles the APSTA connected event.
 * @param None
 * @return None
 */
static void EventAPSTAConnected(void *event_data)
{
    wifi_event_ap_staconnected_t *event = (wifi_event_ap_staconnected_t *)event_data;
    ESP_LOGI(TAG, "station " MACSTR " join, AID=%d",
             MAC2STR(event->mac), event->aid);
}
/**
 * @brief EventAPSTADisconnected() handles the APSTA disconnected event.
 * @param None
 * @return None
 */
static void EventAPSTADisconnected(void *event_data)
{
    wifi_event_ap_stadisconnected_t *event = (wifi_event_ap_stadisconnected_t *)event_data;
    ESP_LOGD(TAG, "station " MACSTR " leave, AID=%d",
             MAC2STR(event->mac), event->aid);
}
/**
 * @brief IPEventSTAGotIP() handles the STA IP event.
 * @param None
 * @return None
 */
static void IPEventSTAGotIP(void *event_data)
{
    ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
    ESP_LOGD(TAG, "got ip:" IPSTR, IP2STR(&event->ip_info.ip));
    sprintf(device_data.devIP, IPSTR, IP2STR(&event->ip_info.ip));
    s_retry_num = 0;
    xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
}
/**
 * @brief wifi_event_handler() is event handling function that looks for wifi based events.
 *
 * @param arg
 * @param event_base
 * @param event_id
 * @param event_data
 */
static void wifi_event_handler(void *arg, esp_event_base_t event_base,
                               int32_t event_id, void *event_data)
{
    switch (event_id)
    {
        case WIFI_EVENT_STA_CONNECTED:
            {
                EventSTAConnected();
            }
            break;
        case WIFI_EVENT_STA_START:
            {
                esp_wifi_connect();
            }
            break;
        case WIFI_EVENT_STA_DISCONNECTED:
            {
                EventSTADisconnected();
            }
            break;
        case WIFI_EVENT_AP_STACONNECTED:
            {
                EventAPSTAConnected(event_data);
            }
            break;
        case WIFI_EVENT_AP_STADISCONNECTED:
            {
                EventAPSTADisconnected(event_data);
            }
            break;
        default:
            break;
    }
}

/**
 * @brief ip_event_handler() is event handling function that looks for ip based events.
 *
 * @param arg
 * @param event_base
 * @param event_id
 * @param event_data
 */
static void ip_event_handler(void *arg, esp_event_base_t event_base,
                             int32_t event_id, void *event_data)
{
    switch (event_id)
    {
        case IP_EVENT_STA_GOT_IP:
            {
                IPEventSTAGotIP(event_data);
            }
            break;

        default:
            break;
    }
}
static void Wifi_AP(void)
{
    wifi_config_t wifi_config_ap = {
        .ap = {
            .ssid           = ESP_WIFI_SSIDAP,
            .channel        = 2,
            .ssid_len       = strlen(ESP_WIFI_SSIDAP),
            .password       = ESP_WIFI_PASSAP,
            .max_connection = MAX_STA_CONN,
            .authmode       = WIFI_AUTH_WPA_WPA2_PSK},
    };

    if (strlen(ESP_WIFI_PASSAP) == 0)
    {
        wifi_config_ap.ap.authmode = WIFI_AUTH_OPEN;
    }

    esp_wifi_set_config(ESP_IF_WIFI_AP, &wifi_config_ap);
    ESP_LOGI(TAG, "wifi_init_ap finished");
}

void Wifi_STA(void)
{
    GetWifiCredential(device_data.credentials.wifi_ssid, device_data.credentials.wifi_password);
    if (strcmp(device_data.credentials.wifi_ssid, "") && strcmp(device_data.credentials.wifi_password, ""))  //* IF SSID AND PASSWORD BOTH EXIST
    {
        wifi_config_t wifi_config_sta = {
            .sta = {
                .threshold.authmode = WIFI_AUTH_WPA2_PSK,

                .pmf_cfg = {
                    .capable  = true,
                    .required = false},
            },
        };
        sprintf((char *)wifi_config_sta.sta.ssid, "%s", (char *)device_data.credentials.wifi_ssid);
        sprintf((char *)wifi_config_sta.sta.password, "%s", (char *)device_data.credentials.wifi_password);
        ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config_sta));

        printf("Wifi configuration  %s   , %s  \n", device_data.credentials.wifi_ssid, device_data.credentials.wifi_password);
    }
    else if (strcmp(device_data.credentials.wifi_ssid, "") && !strcmp(device_data.credentials.wifi_password, ""))  //* PASSWORD DOES NOT EXIST
    {
        wifi_config_t wifi_config_sta = {
            .sta = {
                .threshold.authmode = WIFI_AUTH_OPEN,

                .pmf_cfg = {
                    .capable  = true,
                    .required = false},
            },
        };
        sprintf((char *)wifi_config_sta.sta.ssid, "%s", (char *)device_data.credentials.wifi_ssid);
        sprintf((char *)wifi_config_sta.sta.password, "%s", "");
        ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config_sta));
    }
    if (!strcmp(device_data.credentials.wifi_ssid, ""))  //* IF SSID DOES NOT EXIST
    {
        ESP_LOGE(TAG, "Mode changed to AP");
        ESP_ERROR_CHECK(esp_wifi_stop());
        ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
        Wifi_AP();
    }
    ESP_LOGD(TAG, "wifi_init_sta finished.");
}

static void Wifi_AP_STA(void)
{
    Wifi_AP();
    Wifi_STA();
}
/**
 * @brief Initialize the wifi in STA mode, initialize the nvs flash, create events for wifi and ip. it also initializes the web server event handlers
 * @param None
 * @return None
 */
static void wifi_init_sta_and_webserver(void)
{
    NVS_init();
    s_wifi_event_group = xEventGroupCreate();

    ESP_ERROR_CHECK(esp_netif_init());
    //ESP_ERROR_CHECK(esp_event_loop_create_default());

    esp_event_handler_instance_t instance_any_id;
    esp_event_handler_instance_t instance_got_ip;

    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT,
                                                        ESP_EVENT_ANY_ID,
                                                        &wifi_event_handler,
                                                        NULL,
                                                        &instance_any_id));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT,
                                                        IP_EVENT_STA_GOT_IP,
                                                        &ip_event_handler,
                                                        NULL,
                                                        &instance_got_ip));

    static httpd_handle_t server = NULL;

    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_AP_STAIPASSIGNED, &connect_handler, &server));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, WIFI_EVENT_STA_CONNECTED, &connect_handler, &server));

    esp_netif_create_default_wifi_ap();

    esp_netif_t *sta_netif = esp_netif_create_default_wifi_sta();
    assert(sta_netif);

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    Wifi_STA();  // use the new ssid and pswd

    ESP_ERROR_CHECK(esp_wifi_start());
}

void WifiInit()
{
    wifi_init_sta_and_webserver();
}
