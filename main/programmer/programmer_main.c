
#include "driver/gpio.h"
#include "esp_eth.h"
#include "esp_netif.h"
#include "hotspot.h"
// #include "mdns.h"
#include "nvs_flash.h"
#include <esp_event.h>
#include <esp_log.h>
#include <esp_system.h>
#include <esp_wifi.h>
#include <nvs_flash.h>
#include <sys/param.h>

// #include "protocol_examples_common.h"
#include <esp_http_server.h>

// #include <wifi_provisioning/manager.h>
// #include <wifi_provisioning/scheme_softap.h>

#include "programmer_main.h"
#define BLINK_GPIO 2

uint8_t wifiStatus = 0;
#define MDNS_INSTANCE "smartknit web server"


void programmer_main(void)
{
    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    WifiInit();
}
