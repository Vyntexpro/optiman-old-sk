#include "esp_netif.h"
#include <esp_event.h>
#include <esp_http_server.h>
#include <esp_log.h>
#include <sys/param.h>

#include "cJSON.h"
#include "data_store_nvs.h"
#include "fram/fram.h"
#include "hotspot.h"
#include "http_request.h"
#include "rfid/rfid.h"
#include "scan.h"
#include "wi_fi/wi_fi.h"
#include "firmware_version/firmware_version.h"
#include "queues.h"
#include "semaphore_mutex.h"
#include "mesh/node_dev_write_bts.h"
#define RFID_TAG_LEN 14
#define SK_VERSION   "SKVX06"
extern char rfid_tag[RFID_TAG_LEN];

static const char *TAG = "http_request";
extern uint8_t is_api_hit;
extern uint8_t is_rfid_scanned;
uint8_t buzzer_signal = 1;
static esp_err_t webserverDrvResponse(httpd_req_t *req, uint8_t status, char *responseMsg, const char *httpPdResponseCode, char *deviceId);
static esp_err_t scan_get_handler(httpd_req_t *req)
{
    char *buf;
    size_t buf_len;

    /* Get header value string length and allocate memory for length + 1,
     * extra byte for null termination */
    buf_len = httpd_req_get_hdr_value_len(req, "Host") + 1;
    if (buf_len > 1)
    {
        buf = malloc(buf_len);
        /* Copy null terminated value string into buffer */
        if (httpd_req_get_hdr_value_str(req, "Host", buf, buf_len) == ESP_OK)
        {
            ESP_LOGD(TAG, "Found header => Host: %s", buf);
        }
        free(buf);
    }
    wifi_scan();
    const char *resp_str = (const char *)scan_list;

    httpd_resp_send(req, resp_str, HTTPD_RESP_USE_STRLEN);

    /* After sending the HTTP response the old HTTP request
     * headers are lost. Check if HTTP request headers can be read now. */
    if (httpd_req_get_hdr_value_len(req, "Host") == 0)
    {
        ESP_LOGD(TAG, "Request headers lost");
    }
    return ESP_OK;
}

static const httpd_uri_t scan = {
    .uri      = "/api/wifiscan",
    .method   = HTTP_GET,
    .handler  = scan_get_handler,
    .user_ctx = "WiFi Scan!"};

/* An HTTP POST handler */
static esp_err_t wifi_post_handler(httpd_req_t *req)
{
    char buf[400];
    int ret, remaining = req->content_len;

    while (remaining > 0)
    {
        /* Read the data for the request */
        if ((ret = httpd_req_recv(req, buf,
                                  MIN(remaining, sizeof(buf)))) <= 0)
        {
            if (ret == HTTPD_SOCK_ERR_TIMEOUT)
            {
                /* Retry receiving if timeout occurred */
                continue;
            }
            return ESP_FAIL;
        }

        remaining -= ret;

        /* Log data received */
        ESP_LOGD(TAG, "=========== RECEIVED DATA ==========");
        ESP_LOGD(TAG, "%.*s", ret, buf);
        ESP_LOGD(TAG, "====================================");
        cJSON *recv_json = cJSON_Parse(buf);
        if (recv_json)
        {
            const cJSON *ssid_buff = cJSON_GetObjectItemCaseSensitive(recv_json, "ssid");
            const cJSON *pswd_buff = cJSON_GetObjectItemCaseSensitive(recv_json, "password");
            const cJSON *ip_buff   = cJSON_GetObjectItemCaseSensitive(recv_json, "server_ip_address");

            if (cJSON_IsString(ssid_buff) && (ssid_buff->valuestring != NULL) &&
                (cJSON_IsString(pswd_buff) && (pswd_buff->valuestring != NULL)))
            {
                printf("Checking ssid \"%s\"\n", ssid_buff->valuestring);
                printf("Checking password \"%s\"\n", pswd_buff->valuestring);
                SetWifiCredential(ssid_buff->valuestring, pswd_buff->valuestring);
            }
            else
            {
                printf("Checking ssid \"%s\"\n", ssid_buff->valuestring);
                printf("Checking password \"%s\"\n", "");
                SetWifiCredential(ssid_buff->valuestring, "");
            }
            if ((cJSON_IsString(ip_buff) && (pswd_buff->valuestring != NULL)))
            {
                printf("Checking Ip \"%s\"\n", ip_buff->valuestring);
                SetIpAddress(ip_buff->valuestring);
                httpd_resp_set_status(req, HTTPD_200);
            }
            char *basic_auth_resp = "{ \"RESULT\" : \"SUCCESS\" }";
            httpd_resp_set_status(req, HTTPD_200);
            httpd_resp_set_type(req, "application/json");
            httpd_resp_set_hdr(req, "Connection", "keep-alive");

            if (httpd_resp_send(req, basic_auth_resp, strlen(basic_auth_resp)) == ESP_OK)
            {
                xTaskNotifyGive(xBuzzerTask);
                vTaskDelay(10 * 1000 / portTICK_PERIOD_MS);
                esp_restart();
            }
        }
        else
        {
            /* Send back the same data */
            httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "Wrong key value pairs");
        }
    }
    return ESP_OK;
}

static const httpd_uri_t wifi = {
    .uri      = "/api/wificredential",
    .method   = HTTP_POST,
    .handler  = wifi_post_handler,
    .user_ctx = "Credential passed"};

static esp_err_t scancard_get_handler(httpd_req_t *req)
{
    is_api_hit = 1;
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");

#ifndef RC522
    uint32_t counter = (uint32_t)(esp_timer_get_time() / 1000);

    while (!is_rfid_scanned && ((uint32_t)(esp_timer_get_time() / 1000) - counter) < 3000)  // wait for card for 3s to get scanned
    {
        vTaskDelay(100 / portTICK_RATE_MS);
    }
    is_rfid_scanned = 0;

#elif RDM6300
    get_tag(rfid_tag, RFID_TAG_LEN);
    ESP_LOGI(TAG, "RFID %s", rfid_tag);
#endif  //RDM6300

    const char *resp_str = ((const char *)rfid_tag);
    httpd_resp_send(req, resp_str, HTTPD_RESP_USE_STRLEN);
    memset(&rfid_tag, 0, sizeof(rfid_tag));
    return ESP_OK;
}

static const httpd_uri_t scancard = {
    .uri     = "/api/scancard",
    .method  = HTTP_GET,
    .handler = scancard_get_handler};

static esp_err_t status_handler(httpd_req_t *req)
{
    const char resp_str[] = "Device is Active";
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    httpd_resp_send(req, resp_str, HTTPD_RESP_USE_STRLEN);

    return ESP_OK;
}

static const httpd_uri_t status = {
    .uri     = "/api/status",
    .method  = HTTP_GET,
    .handler = status_handler};

static esp_err_t get_serial_number_handler(httpd_req_t *req)
{
    char buf[500];
    char year[10];
    char number[10];
    char condition[10];
    char macStr[20];
    char serial[100];
    if (httpd_req_get_hdr_value_str(req, "Authorization", buf, sizeof(buf)) == ESP_OK)
    {
        if (!(strcmp(buf, "smartknit")))
        {
            ESP_LOGI(TAG, "serial %s", buf);

            eeprom_read("devdata", "year", year, NVS_STR);
            eeprom_read("devdata", "number", number, NVS_STR);
            eeprom_read("devdata", "condition", condition, NVS_STR);
            sprintf(macStr, ":%02x%02x%02x%02x%02x%02x", device_data.deviceUId[0], device_data.deviceUId[1], device_data.deviceUId[2], device_data.deviceUId[3], device_data.deviceUId[4], device_data.deviceUId[5]);

            if ((year != NULL) && (condition != NULL) && (number != NULL))
            {

                sprintf(serial, "%s%s%s%s%s", SK_VERSION, year, number, macStr, condition);
                webserverDrvResponse(req, 1, serial, HTTPD_200, "0");
            }
            else
            {
                webserverDrvResponse(req, 0, "No Serial", HTTPD_200, "0");
            }
        }
        else
        {
            ESP_LOGI(TAG, "UNAUTHORIZATION HEADER %s", buf);
            webserverDrvResponse(req, 0, " NOT AUTHORIZED", HTTPD_404, "0");
        }
    }
    else
    {
        ESP_LOGI(TAG, "UNAUTHORIZATION HEADER %s", buf);
        webserverDrvResponse(req, 0, " NOT AUTHORIZED", HTTPD_404, "0");
    }
    return ESP_OK;
}
static esp_err_t firmware_version_handler(httpd_req_t *req)
{
    /* Send response with custom headers and body set as the
     * string passed in user context*/
    const char resp_str[] = FIRMWARE_VERSION;
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    httpd_resp_send(req, resp_str, HTTPD_RESP_USE_STRLEN);

    return ESP_OK;
}
static esp_err_t webserverDrvResponse(httpd_req_t *req, uint8_t status, char *responseMsg, const char *httpPdResponseCode, char *deviceId)
{
    char authResponse[256];
    if (!strcmp(HTTPD_200, httpPdResponseCode))
    {
        sprintf(authResponse, "{\"Status\":%d,\"DeviceId\":\"%s\", \"Msg\": \"%s\"}", status, deviceId, responseMsg);
    }
    else if (!strcmp(HTTPD_404, httpPdResponseCode))
    {
        sprintf(authResponse, "This URL does not exit/Header is not set or incorrect, not auth");
    }
    else
    {
        sprintf(authResponse, "{\"Status\":%d, \"Msg\": \"%s\"}", status, responseMsg);
    }
    httpd_resp_set_status(req, httpPdResponseCode);
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "connection", "keep-alive");
    httpd_resp_send(req, authResponse, strlen(authResponse));
    return ESP_OK;
}

static esp_err_t set_serial_number_handler(httpd_req_t *req)
{
    char buf[100] = {0x00};
    int ret, remaining = req->content_len;

    while (remaining > 0)
    {
        /* Read the data for the request */
        if ((ret = httpd_req_recv(req, buf, MIN(remaining, sizeof(buf)))) <= 0)
        {
            if (ret == HTTPD_SOCK_ERR_TIMEOUT)
            {
                /* Retry receiving if timeout occurred */
                continue;
            }
            return ESP_FAIL;
        }

        remaining -= ret;

        char buf1[32];
        char year[10];
        char number[10];
        char condition[10];
        char serial[100];
        char macStr[20];

        if (httpd_req_get_hdr_value_str(req, "Authorization", buf1, sizeof(buf)) == ESP_OK)
        {
            ESP_LOGI(TAG, "FOUND AUTHORIZATION HEADER %s", buf1);
            if (!(strcmp(buf1, "smartknit")))
            {

                ESP_LOGI(TAG, "=========== RECEIVED SERIAL N0 ==========");
                ESP_LOGI(TAG, "%.*s", ret, buf);
                ESP_LOGI(TAG, "====================================");

                cJSON *recv_json      = cJSON_Parse(buf);
                cJSON *year_buff      = cJSON_GetObjectItem(recv_json, "year");
                cJSON *number_buff    = cJSON_GetObjectItem(recv_json, "devicenum");
                cJSON *condition_buff = cJSON_GetObjectItem(recv_json, "status");

                if ((cJSON_IsString(year_buff) && (year_buff->valuestring != NULL)) &&
                    (cJSON_IsString(number_buff) && (number_buff->valuestring != NULL)) &&
                    (cJSON_IsString(condition_buff) && (condition_buff->valuestring != NULL)))
                {
                    if ((strlen(year_buff->valuestring) == 2) && (strlen(number_buff->valuestring) == 6) && (strlen(condition_buff->valuestring) == 1))
                    {
                        ESP_LOGI(TAG, "Checking year number \"%s\"\n", year_buff->valuestring);
                        ESP_LOGI(TAG, "Checking number \"%s\"\n", number_buff->valuestring);
                        ESP_LOGI(TAG, "Checking New/Mod/Rep \"%s\"\n", condition_buff->valuestring);

                        //* Need to integrate my NVS functions of Read and Write functions
                        eeprom_write("devdata", "year", year_buff->valuestring, NVS_STR);
                        eeprom_write("devdata", "number", number_buff->valuestring, NVS_STR);
                        eeprom_write("devdata", "condition", condition_buff->valuestring, NVS_STR);

                        eeprom_read("devdata", "year", year, NVS_STR);
                        eeprom_read("devdata", "number", number, NVS_STR);
                        eeprom_read("devdata", "condition", condition, NVS_STR);
                        sprintf(macStr, ":%02x%02x%02x%02x%02x%02x", device_data.deviceUId[0], device_data.deviceUId[1], device_data.deviceUId[2], device_data.deviceUId[3], device_data.deviceUId[4], device_data.deviceUId[5]);
                        if ((year != NULL) && (condition != NULL) && (number != NULL))
                        {

                            sprintf(serial, "%s%s%s%s%s", SK_VERSION, year, number, macStr, condition);
                            webserverDrvResponse(req, 1, serial, HTTPD_200, "0");
                        }
                        else
                        {
                            webserverDrvResponse(req, 0, "No Serial", HTTPD_200, "0");
                        }
                        cJSON_Delete(recv_json);
                    }
                    else
                    {
                        /* Send back the same data */
                        ESP_LOGI(TAG, "UNAUTHORIZATION HEADER 1 %s", buf);
                        webserverDrvResponse(req, 0, "Something wrong in provided data", HTTPD_400, "0");
                    }
                }
                else
                {
                    /* Send back the same data */
                    ESP_LOGI(TAG, "UNAUTHORIZATION HEADER 2 %s", buf);
                    webserverDrvResponse(req, 0, "Something wrong in provided data", HTTPD_400, "0");
                }
            }
            else
            {
                ESP_LOGI(TAG, "UNAUTHORIZATION HEADER 3 %s", buf);
                webserverDrvResponse(req, 0, "Something wrong in provided data", HTTPD_400, "0");
            }
        }
        else
        {
            // todo make function, for making response to application
            ESP_LOGI(TAG, "UNAUTHORIZATION HEADER %s", buf);
            webserverDrvResponse(req, 0, " NOT AUTHORIZED", HTTPD_404, "0");
        }
    }
    return ESP_OK;
}
static const httpd_uri_t version = {
    .uri     = "/api/version",
    .method  = HTTP_GET,
    .handler = firmware_version_handler};
static const httpd_uri_t GetSerialNumber = {
    .uri     = "/api/GetSerialNumber",
    .method  = HTTP_GET,
    .handler = get_serial_number_handler};
static const httpd_uri_t SetSerialNumber = {
    .uri     = "/api/SetSerialNumber",
    .method  = HTTP_POST,
    .handler = set_serial_number_handler};

esp_err_t http_404_error_handler(httpd_req_t *req, httpd_err_code_t err)
{
    if (strcmp("/api/scancard", req->uri) == 0)
    {
        httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "/api/scancard URI is not available");
        /* Return ESP_OK to keep underlying socket open */
        return ESP_OK;
    }
    else if (strcmp("/api/status", req->uri) == 0)
    {
        httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "/api/status URI is not available");
        return ESP_OK;
    }
    else if (strcmp("/api/version", req->uri) == 0)
    {
        httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "/api/version URI is not available");
        return ESP_OK;
    }
    httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "Some 404 error message");
    return ESP_FAIL;
}

httpd_handle_t start_webserver(void)
{
    httpd_handle_t server   = NULL;
    httpd_config_t config   = HTTPD_DEFAULT_CONFIG();
    config.lru_purge_enable = true;
    // Start the httpd server
    ESP_LOGI(TAG, "Starting server on port: '%d'", config.server_port);
    if (httpd_start(&server, &config) == ESP_OK)
    {
        ESP_LOGI(TAG, "Registering URI handlers");
        httpd_register_uri_handler(server, &scancard);
        httpd_register_uri_handler(server, &status);
        httpd_register_uri_handler(server, &scan);
        httpd_register_uri_handler(server, &wifi);
        httpd_register_uri_handler(server, &version);
        httpd_register_uri_handler(server, &SetSerialNumber);
        httpd_register_uri_handler(server, &GetSerialNumber);
        wifiStatus = 1;
        return server;
    }

    ESP_LOGI(TAG, "Error starting server!");
    return NULL;
}

static void stop_webserver(httpd_handle_t server)
{
    wifiStatus = 0;
    httpd_stop(server);
}

void disconnect_handler(void *arg, esp_event_base_t event_base,
                        int32_t event_id, void *event_data)
{
    httpd_handle_t *server = (httpd_handle_t *)arg;
    if (*server)
    {
        ESP_LOGI(TAG, "Stopping webserver");
        stop_webserver(*server);
        *server = NULL;
    }
}

void connect_handler(void *arg, esp_event_base_t event_base,
                     int32_t event_id, void *event_data)
{
    httpd_handle_t *server = (httpd_handle_t *)arg;
    if (*server == NULL)
    {
        ESP_LOGI(TAG, "Starting webserver");
        *server = start_webserver();
    }
}
