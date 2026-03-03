#include "firmware_version/firmware_version.h"
#include "wi_fi/wi_fi.h"
#include "main.h"
#include "sdkconfig.h"


#include "esp_event.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "esp_http_server.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include <string.h>


#include "fram/fram.h"
#include "lwip/err.h"
#include "lwip/sys.h"
#include "semaphore_mutex.h"
/* The examples use WiFi configuration that you can set via project configuration menu

   If you'd rather not, just change the below entries to strings with
   the config you want - ie #define EXAMPLE_WIFI_SSID "mywifissid"
*/

#define WIFI_SSID_MAX_LEN 32
#define WIFI_PASS_MAX_LEN 64
#define SOFTAP_SSID       "OptiMan"
#define SOFTAP_PASS       "12345678"


// #define EXAMPLE_ESP_WIFI_SSID CONFIG_ROUTER_SSID
// #define EXAMPLE_ESP_WIFI_PASS CONFIG_ROUTER_PASSWORD
// #define SET_CREDENTIALS_      0
// #define EXAMPLE_ESP_MAXIMUM_RETRY 10000

/* FreeRTOS event group to signal when we are connected*/
// static EventGroupHandle_t s_wifi_event_group;

/* The event group allows multiple bits for each event, but we only care about two events:
 * - we are connected to the AP with an IP
 * - we failed to connect after the maximum amount of retries */
#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT      BIT1
uint8_t crUID[5] = {0};

static const char *TAG = "wifi station";

static int s_retry_num = 0;
// Start HTTP Server for SoftAP Web Interface
static httpd_handle_t start_webserver(void);


static bool is_valid_ip(const char *ip);

void normalize_ip(char *ip)
{
    int a, b, c, d;
    char temp[20] = {0};

    // Convert octal-like segments into proper decimal values
    if (sscanf(ip, "%d.%d.%d.%d", &a, &b, &c, &d) == 4)
    {
        snprintf(temp, sizeof(temp), "%d.%d.%d.%d", a, b, c, d);
        strncpy(ip, temp, 20);
    }
}

void clean_ip(char *ip)
{
    int start = 0, end = strlen(ip) - 1;

    // Remove leading spaces/newlines
    while (ip[start] == ' ' || ip[start] == '\r' || ip[start] == '\n')
        start++;

    // Remove trailing spaces/newlines
    while (end > start && (ip[end] == ' ' || ip[end] == '\r' || ip[end] == '\n'))
        end--;

    // Shift string left and terminate correctly
    memmove(ip, ip + start, end - start + 1);
    ip[end - start + 1] = '\0';
}

void url_decode1(char *decoded, const char *encoded, int max_length)
{
    char hex[3] = {0};
    int i, j = 0;

    for (i = 0; encoded[i] != '\0' && j < max_length - 1; i++)
    {
        if (encoded[i] == '%' && isxdigit(encoded[i + 1]) && isxdigit(encoded[i + 2]))
        {
            hex[0]       = encoded[i + 1];
            hex[1]       = encoded[i + 2];
            decoded[j++] = (char)strtol(hex, NULL, 16);
            i += 2;
        }
        else if (encoded[i] == '+')
        {
            decoded[j++] = ' ';  // Convert `+` to space
        }
        else
        {
            decoded[j++] = encoded[i];
        }
    }
    decoded[j] = '\0';  // Null-terminate the decoded string
}


static bool is_valid_ip(const char *ip)
{
    ESP_LOGI(TAG, "Validating IP: '%s'", ip);

    int num, dots = 0;
    char temp[20];
    strncpy(temp, ip, sizeof(temp) - 1);
    temp[sizeof(temp) - 1] = '\0';  // Ensure null termination

    char *token       = strtok(temp, ".");
    int segment_count = 0;

    while (token)
    {
        ESP_LOGI(TAG, "Checking segment: '%s'", token);

        if (strlen(token) > 3)
            return false;  // Each segment max 3 digits
        for (int i = 0; token[i] != '\0'; i++)
        {
            if (!isdigit(token[i]))
                return false;  // Ensure only numbers
        }
        num = atoi(token);
        if (num < 0 || num > 255)
            return false;  // Must be in range 0-255

        segment_count++;
        token = strtok(NULL, ".");
        if (token)
            dots++;  // Only count dots when there's a next segment
    }

    ESP_LOGI(TAG, "Total Segments Counted: %d", segment_count);
    ESP_LOGI(TAG, "Total Dots Counted: %d", dots);

    return (segment_count == 4 && dots == 3);  // Must have exactly 4 segments & 3 dots
}


// Stop HTTP Server
//static void stop_webserver(httpd_handle_t server);
// Function Prototypes
void wifi_init_sta();  // Add this to declare the function
// SoftAP Mode Configuration
void start_softap_mode()
{
    ESP_LOGI(TAG, "Starting SoftAP mode for WiFi provisioning...");
    device_data.is_soft_sp_server = true;
    esp_netif_t *ap_netif         = esp_netif_create_default_wifi_ap();
    if (ap_netif == NULL)
    {
        ESP_LOGE(TAG, "Failed to create SoftAP network interface!");
        return;
    }

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));

    wifi_config_t wifi_config = {
        .ap = {
            .ssid           = SOFTAP_SSID,
            .ssid_len       = strlen(SOFTAP_SSID),
            .max_connection = 4,
            .authmode       = WIFI_AUTH_WPA_WPA2_PSK}};

    if (strlen(SOFTAP_PASS) >= 8)
    {
        strncpy((char *)wifi_config.ap.password, SOFTAP_PASS, sizeof(wifi_config.ap.password));
    }
    else
    {
        ESP_LOGW(TAG, "SoftAP password too short! Switching to OPEN mode.");
        wifi_config.ap.authmode = WIFI_AUTH_OPEN;
        memset(wifi_config.ap.password, 0, sizeof(wifi_config.ap.password));
    }

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "SoftAP started. SSID: %s, Password: %s", SOFTAP_SSID, SOFTAP_PASS);

    start_webserver();
}
static inline void uid5_to_dec10(const uint8_t uid[5], char out[11])
{
    for (int i = 0; i < 5; i++)
    {
        // write exactly 2 chars, no risk of truncation
        sprintf(&out[i * 2], "%02d", uid[i]);
    }
    out[10] = '\0';  // final null terminate
}


// HTTP GET handler - Serves the HTML page
static esp_err_t get_handler(httpd_req_t *req)
{
    // Get stored SSID, password, and IP
    GetWifiCredential(device_data.credentials.wifi_ssid, device_data.credentials.wifi_password);
    GetIpAddress(device_data.credentials.server_ip);

    // NEW: read already-saved CR-Card UID and convert to 10-char hex string
    uint8_t crUID[5] = {0};
    GetCRCardUID(crUID);  // <- your existing FRAM read

    char crUID_str[11] = {0};
    uid5_to_dec10(crUID, crUID_str);
    uint8_t macv[6];
    esp_read_mac(macv, ESP_MAC_WIFI_STA);  // read WiFi station MAC

    char mac_str[18];  // "AA:BB:CC:DD:EE:FF"
    snprintf(mac_str, sizeof(mac_str),
             "%02x:%02x:%02x:%02x:%02x:%02x",
             macv[0], macv[1], macv[2], macv[3], macv[4], macv[5]);
    ESP_LOGI(TAG, "CR-Card UID (decimal): %s", crUID_str);
    char html_response[3048];  // Buffer for the HTML page
    snprintf(html_response, sizeof(html_response),
             "<!DOCTYPE html>"
             "<html lang=\"en\">"
             "<head>"
             "<meta charset=\"UTF-8\">"
             "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">"
             "<title>Device Configuration</title>"
             "<style>"
             "* { box-sizing: border-box; }"
             "body {"
             "  margin: 50px;"
             "  font-family: 'Segoe UI', Roboto, 'Helvetica Neue', Arial, 'Noto Sans', 'Liberation Sans', sans-serif;"
             "  font-size: 1.1rem;"
             "  font-weight: 400;"
             "  line-height: 1.6;"
             "  color: #066;"
             "  background-color: #f4f9f2;"
             "  text-align: center;"
             "}"
             "h1, h2 { text-align: center; }"
             "h1 { font-size: 2.5rem; margin-bottom: 0.5em; }"
             "h2 { font-size: 1.75rem; margin-bottom: 1.5em; }"
             "form {"
             "  margin: 0 auto;"
             "  width: 400px;"
             "  padding: 20px;"
             "  background-color: #f5f5f5;"
             "  border: 2px solid #005;"
             "  border-radius: 10px;"
             "  text-align: left;"
             "}"
             "label { font-weight: bold; margin-top: 1rem; display: block; }"
             "input {"
             "  width: 100%%;"
             "  padding: 10px;"
             "  margin: 0.5em 0;"
             "  border: 1.5px solid #005;"
             "  border-radius: 5px;"
             "  font-size: 1rem;"
             "}"
             "input[type=\"text\"], input[type=\"password\"] { font-size: 1rem; padding: 0.75rem; }"
             "span1 { font-size: 0.75rem; color: #666; }"
             ".button-container {"
             "  display: flex;"
             "  justify-content: space-between;"
             "  margin-top: 1.5em;"
             "}"
             ".button-container button {"
             "  width: 48%%;"
             "  padding: 10px;"
             "  background-color: #044;"
             "  color: #fff;"
             "  font-size: 1.1rem;"
             "  border-radius: 25px;"
             "  border: none;"
             "  cursor: pointer;"
             "}"
             ".button-container button:hover { background-color: #046; }"
             ".toggle-container { display: flex; align-items: center; justify-content: space-between; }"
             ".toggle-container label { font-size: 14px; cursor: pointer; }"
             "</style>"
             "</head>"
             "<body>"
             "<h1>OPTIMAN</h1>"
             "<h2>Device Configuration</h2>"
             "<p><b>Device MAC:</b> %s</p>"
             "<form action=\"/set_wifi\" method=\"post\">"
             "<label>SSID:<input type=\"text\" name=\"ssid\" value=\"%s\" required></label>"
             "<label>Password:<input type=\"password\" id=\"password\" name=\"password\" value=\"%s\" required></label>"
             "<div class=\"toggle-container\">"
             "<label><input type=\"checkbox\" onclick=\"togglePassword()\"> Show Password</label>"
             "</div>"
             "<label>Server IP:<input type=\"text\" name=\"server_ip\" value=\"%s\" required></label>"
             "<label>Configuration Card:<input type=\"text\" name=\"cr_card\" value=\"%s\" maxlength=\"10\" required></label>"
             "<label>No. of Tries:<input type=\"number\" name=\"no_tries\" value=\"%.0f\" min=\"0\"></label>"
             "<label>Delay(ms):<input type=\"number\" name=\"delay\" value=\"%.0f\" min=\"0\"></label>"
             "<div class=\"button-container\">"
             "<button type=\"submit\">Update</button>"
             "<button type=\"button\" onclick=\"restartDevice()\">Restart Device</button>"
             "</div>"
             "</form>"
             "<script>"
             "function togglePassword() {"
             "  var passField = document.getElementById('password');"
             "  passField.type = (passField.type === 'password') ? 'text' : 'password';"
             "}"
             "function restartDevice() { fetch('/restart').then(() => alert('Restarting...')); }"
             "</script>"
             "</body>"
             "</html>",
             mac_str,
             device_data.credentials.wifi_ssid,
             device_data.credentials.wifi_password,
             device_data.credentials.server_ip, crUID_str, device_data.energy_parameter.power, device_data.energy_parameter.volts);

    httpd_resp_send(req, html_response, strlen(html_response));
    return ESP_OK;
}
static esp_err_t restart_handler(httpd_req_t *req)
{
    httpd_resp_send(req, "Restarting ESP32...", HTTPD_RESP_USE_STRLEN);
    vTaskDelay(1000 / portTICK_PERIOD_MS);
    esp_restart();
    return ESP_OK;
}

// Register the restart URI
httpd_uri_t uri_restart = {
    .uri      = "/restart",
    .method   = HTTP_GET,
    .handler  = restart_handler,
    .user_ctx = NULL};
char cr_card_uid[11] = {0};  // for 10-digit UID + null
// HTTP POST handler - Receives WiFi credentials
static esp_err_t post_handler(httpd_req_t *req)
{
    int total_len = req->content_len;  // Get total content length
    ESP_LOGI(TAG, "Received HTTP POST request, Content Length: %d", total_len);

    if (total_len >= 512)  // 🚀 Prevent extremely large inputs
    {
        ESP_LOGW(TAG, "Request too large! Returning error.");
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Request Too Large");
        return ESP_FAIL;
    }

    char *buf = malloc(total_len + 1);  // Allocate memory dynamically
    if (!buf)
    {
        ESP_LOGE(TAG, "Failed to allocate memory for POST request");
        return ESP_FAIL;
    }

    int ret = httpd_req_recv(req, buf, total_len);
    if (ret <= 0)
    {
        free(buf);
        if (ret == HTTPD_SOCK_ERR_TIMEOUT)
        {
            ESP_LOGW(TAG, "Timeout receiving POST data");
            return ESP_FAIL;
        }
        return ESP_FAIL;
    }

    buf[total_len] = '\0';  // Null-terminate buffer

    ESP_LOGI(TAG, "Raw POST Data: %s", buf);  // 🚀 Debug log to see the received data

    char ssid[WIFI_SSID_MAX_LEN]     = {0};
    char password[WIFI_PASS_MAX_LEN] = {0};
    char server_ip[16]               = {0};  // IP should be max 15 characters + null terminator
    char tries_str[12]               = {0};  // to hold up to 10-digit number
    char delay_str[12]               = {0};
    // 🚀 Extract SSID, Password & Server IP using strtok()
    char *token = strtok(buf, "&");
    while (token != NULL)
    {
        if (strncmp(token, "ssid=", 5) == 0)
        {
            char encoded_ssid[WIFI_SSID_MAX_LEN] = {0};
            strncpy(encoded_ssid, token + 5, WIFI_SSID_MAX_LEN - 1);

            url_decode1(ssid, encoded_ssid, WIFI_SSID_MAX_LEN);
            ESP_LOGI(TAG, "Decoded SSID: %s", ssid);
        }
        else if (strncmp(token, "password=", 9) == 0)
        {
            char encoded_password[WIFI_PASS_MAX_LEN] = {0};
            strncpy(encoded_password, token + 9, WIFI_PASS_MAX_LEN - 1);

            url_decode1(password, encoded_password, WIFI_PASS_MAX_LEN);
            ESP_LOGI(TAG, "Decoded Password: %s", password);
        }
        else if (strncmp(token, "server_ip=", 10) == 0)  // Extract server IP
        {
            strncpy(server_ip, token + 10, 15);
            clean_ip(server_ip);
            normalize_ip(server_ip);

            ESP_LOGI(TAG, "Normalized Server IP: '%s'", server_ip);
        }
        else if (strncmp(token, "cr_card=", 8) == 0)
        {
            strncpy(cr_card_uid, token + 8, sizeof(cr_card_uid) - 1);
            ESP_LOGI(TAG, "Received CR-Card UID: %s", cr_card_uid);
        }
        else if (strncmp(token, "no_tries=", 9) == 0)
        {
            strncpy(tries_str, token + 9, sizeof(tries_str) - 1);
            ESP_LOGI(TAG, "Received Tries: %s", tries_str);
        }
        else if (strncmp(token, "delay=", 6) == 0)
        {
            strncpy(delay_str, token + 6, sizeof(delay_str) - 1);
            ESP_LOGI(TAG, "Received Delay: %s", delay_str);
        }
        token = strtok(NULL, "&");
    }

    ESP_LOGI(TAG, "Extracted SSID: %s, Password: %s, Server IP: %s", ssid, password, server_ip);
    float tries                        = atoi(tries_str);
    device_data.energy_parameter.power = tries;
    ESP_LOGI(TAG, "Received no. of tries: %f", device_data.energy_parameter.power);
    float delay_soc                    = atoi(delay_str);
    device_data.energy_parameter.volts = delay_soc;
    ESP_LOGI(TAG, "Received delay SOC: %f", device_data.energy_parameter.volts);
    free(buf);  // Free dynamically allocated buffer

    // Validate Server IP (must be exactly 15 characters)
    if (!is_valid_ip(server_ip))
    {
        ESP_LOGE(TAG, "Invalid Server IP received: %s", server_ip);
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid IP Address");
        return ESP_FAIL;
    }

    if (strlen(ssid) == 0 || strlen(password) == 0)
    {
        ESP_LOGW(TAG, "Invalid SSID or Password received!");
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid WiFi Credentials");
        return ESP_FAIL;
    }

    // Save credentials to FRAM
    SetWifiCredential(ssid, password);
    SetIpAddress(server_ip);  // Save server IP
    if (strlen(cr_card_uid) > 0)
    {
        // Convert ASCII string to 5-byte UID if needed
        uint8_t crUID[5] = {0};
        for (int i = 0; i < 5 && (i * 2 + 1) < strlen(cr_card_uid); i++)
        {
            char hex[3] = {cr_card_uid[i * 2], cr_card_uid[i * 2 + 1], '\0'};
            // crUID[i] = (uint8_t) strtol(hex, NULL, 16);  // convert 2 hex chars -> 1 byte
            crUID[i] = (uint8_t)atoi(hex);
        }
        SaveCRCardUID(crUID);
        ESP_LOGI(TAG, "CR-Card UID saved to FRAM");
    }

    // Convert and store no_tries

    SaveEnergyValue(&device_data.energy_parameter.power);
    SaveNeedleTime(&device_data.energy_parameter.volts);
    // Send response
    httpd_resp_send(req, "Device configurations saved! Restarting...", HTTPD_RESP_USE_STRLEN);

    vTaskDelay(2000 / portTICK_PERIOD_MS);
    device_data.is_soft_sp_server = false;
    esp_restart();

    return ESP_OK;
}


// URI Handlers
httpd_uri_t uri_get = {
    .uri      = "/",
    .method   = HTTP_GET,
    .handler  = get_handler,
    .user_ctx = NULL};

httpd_uri_t uri_post = {
    .uri      = "/set_wifi",
    .method   = HTTP_POST,
    .handler  = post_handler,
    .user_ctx = NULL};

// Start HTTP Server
static httpd_handle_t start_webserver(void)
{
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();

    // Increase buffer sizes to prevent "431 Request Header Fields Too Large" errors
    config.max_uri_handlers  = 10;     // Increase the number of URI handlers
    config.stack_size        = 8192;   // Increase stack size
    config.recv_wait_timeout = 10;     // Increase receive timeout
    config.send_wait_timeout = 10;     // Increase send timeout
    config.max_open_sockets  = 7;      // Allow more simultaneous connections
    config.lru_purge_enable  = true;   // Enable LRU purging
    config.task_priority     = 5;      // Ensure server runs with higher priority
    config.ctrl_port         = 32768;  // Ensure control port is large enough

    httpd_handle_t server = NULL;

    if (httpd_start(&server, &config) == ESP_OK)
    {
        httpd_register_uri_handler(server, &uri_get);
        httpd_register_uri_handler(server, &uri_post);
        httpd_register_uri_handler(server, &uri_restart);  // Register restart handler
    }

    return server;
}


static void event_handler(void *arg, esp_event_base_t event_base,
                          int32_t event_id, void *event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START)
    {
        ESP_LOGI(TAG, "connecting to the AP");
        esp_wifi_connect();
    }
    else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED)
    {

        wifi_event_sta_disconnected_t *disconn = (wifi_event_sta_disconnected_t *)event_data;
        ESP_LOGW(TAG, "Disconnected. Reason: %d", disconn->reason);

        device_data.is_wifi_connected = false;
        // device_data.is_access_token_received = false;
        device_data.is_socket_connected = false;
        esp_wifi_connect();
        ESP_LOGI(TAG, "Retrying connection to the AP...");
        vTaskDelay(5000 / portTICK_PERIOD_MS);
    }
    else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP)
    {
        ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
        ESP_LOGI(TAG, "got ip:" IPSTR, IP2STR(&event->ip_info.ip));
        sprintf(device_data.devIP, IPSTR, IP2STR(&event->ip_info.ip));
        s_retry_num                   = 0;
        device_data.is_wifi_connected = true;
    }
}

void wifi_init_sta(void)
{
    ESP_LOGI(TAG, "Initializing WiFi in STA mode...");

    // 🚀 Check if WiFi is already initialized before stopping it
    wifi_mode_t current_mode;
    if (esp_wifi_get_mode(&current_mode) == ESP_OK)
    {
        ESP_LOGI(TAG, "Current WiFi mode: %d. Stopping WiFi before switching to STA mode...", current_mode);
        ESP_ERROR_CHECK(esp_wifi_stop());
        ESP_ERROR_CHECK(esp_wifi_deinit());  // Clean previous WiFi stack
        vTaskDelay(pdMS_TO_TICKS(500));
    }
    else
    {
        ESP_LOGW(TAG, "WiFi is not initialized, skipping stop.");
    }

    // ESP_ERROR_CHECK(esp_netif_init());

    esp_netif_t *wifi_sta_netif = esp_netif_create_default_wifi_sta();
    if (!wifi_sta_netif)
    {
        ESP_LOGE(TAG, "Failed to create default WiFi STA netif");
        return;
    }

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    esp_event_handler_instance_t instance_any_id;
    esp_event_handler_instance_t instance_got_ip;
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT,
                                                        ESP_EVENT_ANY_ID,
                                                        &event_handler,
                                                        NULL,
                                                        &instance_any_id));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT,
                                                        IP_EVENT_STA_GOT_IP,
                                                        &event_handler,
                                                        NULL,
                                                        &instance_got_ip));

    // Ensure you have the correct credentials before proceeding
    // GetWifiCredential(device_data.credentials.wifi_ssid, device_data.credentials.wifi_password);
    // GetIpAddress(device_data.credentials.server_ip);

    if (strlen(device_data.credentials.wifi_ssid) > 0)
    {
        wifi_config_t wifi_config = {
            .sta = {
                .threshold.authmode = WIFI_AUTH_WPA2_PSK,
                .pmf_cfg            = {
                               .capable  = true,
                               .required = false},
            },
        };

        // Copy SSID
        strncpy((char *)wifi_config.sta.ssid, device_data.credentials.wifi_ssid, sizeof(wifi_config.sta.ssid) - 1);
        wifi_config.sta.ssid[sizeof(wifi_config.sta.ssid) - 1] = '\0';

        // Copy Password (fixing the mistake here)
        ESP_LOGI(TAG, "Raw Password Hex:");
        for (int i = 0; i < strlen(device_data.credentials.wifi_password); i++)
        {
            ESP_LOGI(TAG, "0x%02X ", device_data.credentials.wifi_password[i]);
        }

        strncpy((char *)wifi_config.sta.password, device_data.credentials.wifi_password, sizeof(wifi_config.sta.password) - 1);
        wifi_config.sta.password[sizeof(wifi_config.sta.password) - 1] = '\0';  // Null terminate the string to prevent overflow


        ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
        ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));

        ESP_ERROR_CHECK(esp_wifi_start());  // 🚀 Start WiFi in STA mode
        ESP_LOGI(TAG, "WiFi STA mode started. Connecting to SSID: %s", device_data.credentials.wifi_ssid);
    }
    else
    {
        ESP_LOGI(TAG, "No WiFi credentials found. Starting in SoftAP mode.");
        start_softap_mode();
    }

    ESP_LOGI(TAG, "wifi_init_sta finished.");
}


void wifi_initialize(void)
{
    // Initialize NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    ESP_LOGI(TAG, "Initializing TCP/IP stack...");
    ESP_ERROR_CHECK(esp_netif_init());                 // 🚀 Ensure LwIP (TCP/IP stack) is initialized
    ESP_ERROR_CHECK(esp_event_loop_create_default());  // 🚀 Create the event loop

    ESP_LOGI(TAG, "Checking WiFi credentials...");
    GetWifiCredential(device_data.credentials.wifi_ssid, device_data.credentials.wifi_password);
    GetIpAddress(device_data.credentials.server_ip);


    ESP_LOGI(TAG, "Read from FRAM: SSID='%s', Password='%s'",
             device_data.credentials.wifi_ssid, device_data.credentials.wifi_password);

    if (strlen(device_data.credentials.wifi_ssid) > 0 && strlen(device_data.credentials.wifi_password) > 0)
    {
        ESP_LOGI(TAG, "WiFi credentials found. Connecting in Station Mode.");
        wifi_init_sta();  // Start in STA mode
    }
    else
    {
        ESP_LOGW(TAG, "No WiFi credentials found. Starting in SoftAP mode.");
        start_softap_mode();  // Start SoftAP for provisioning
    }
}
