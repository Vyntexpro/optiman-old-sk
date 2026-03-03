#include "server_api/server_api_bts.h"
#include "main.h"
#include "mesh/mesh_definitions.h"
#include "mesh/node_dev_write_bts.h"

static const char *TAG                        = "SERVER_API_BTS: ";
static const char *kapi_user_login_path       = "POST /api/user/device/login HTTP/1.1\r\n";
static const char *kapi_energy_parameter_path = "POST /api/machine-energy HTTP/1.1\r\n";
static const char *kapi_scan_card_path =
    "PUT /api/scanCard/scanCard HTTP/1.1\r\n";
static const char *kapi_set_rgb_parameter_flag =
    "PUT /api/device/update-color-flag/";
static const char *kapi_set_buzzer_parameter_flag =
    "PUT /api/device/update-buzzer-flag/";
static const char *kapi_proc_out_path =
    "PUT /api/scanCard/processCardOut HTTP/1.1\r\n";
static const char *kapi_login_out_path =
    "PUT /api/scanCard/loginCardOut HTTP/1.1\r\n";
static const char *kapi_heartbeat_path =
    "GET /api/device/updateDeviceStatusActive/";
static const char *kapi_server_status =
    "GET /api/device/check-offline-mode/";
static const char *kapi_get_rgb_paramter_path =
    "GET /api/device-color/device/";
static const char *kapi_get_buzzer_parameter_path =
    "GET /api/device-buzzer/device/";
static const char *kapi_order_oper_id_path =
    "GET /api/device/getOrderNOperationIdByDeviceId/";

static const char *kapi_kGetLastRecord_path =
    "GET /api/device/checkOperatorLoginStatusOnDevice/";
static const char *kapi_HTTP_1_1       = "HTTP/1.1\r\n";
static const char *kapi_host           = "HOST:";
static const char *kapi_auth           = "\r\nAuthorization: Bearer";
static const char *kapi_content_type   = "\r\nContent-Type:";
static const char *kapi_content_json   = " application/json\r\n";
static const char *kapi_content_length = "Content-Length:";
static const char *kapi_connection_status =
    "\r\nConnection: keep-alive\r\n\r\n";

bool make_http_request(node_write_t *http_req)
{ESP_LOGI(TAG, "make_http_request recived");
    int length = strlen(http_req->http_req_payload);

    switch (http_req->apiId)
    {
        case kNone:
            /* code */
            break;

        case kSessionToken:  // v1.3
            ESP_LOGI(TAG, "kSessionToken");
            sprintf(http_req->http_request, "%s%s %s%s %s%s %d%s%s",
                    kapi_user_login_path, kapi_host, device_data.credentials.server_ip,
                    kapi_content_type, kapi_content_json, kapi_content_length, length,
                    kapi_connection_status, http_req->http_req_payload);
            break;

        case kScanCard:  // v1.3
            ESP_LOGI(TAG, "kScanCard");
            sprintf(http_req->http_request, "%s%s %s%s %s%s %s%s %d%s%s",
                    kapi_scan_card_path, kapi_host, device_data.credentials.server_ip, kapi_auth,
                    device_data.access_token, kapi_content_type, kapi_content_json,
                    kapi_content_length, length, kapi_connection_status,
                    http_req->http_req_payload);
            break;

        case kProcessCardOut:  // v1.3
            ESP_LOGI(TAG, "kProcessCardOut");
            sprintf(http_req->http_request, "%s%s %s%s %s%s %s%s %d%s%s",
                    kapi_proc_out_path, kapi_host, device_data.credentials.server_ip, kapi_auth,
                    device_data.access_token, kapi_content_type, kapi_content_json,
                    kapi_content_length, length, kapi_connection_status,
                    http_req->http_req_payload);

            break;

        case kLoginCardOut:  // v1.3
            ESP_LOGI(TAG, "kLoginCardOut");
            sprintf(http_req->http_request, "%s%s %s%s %s%s %s%s %d%s%s",
                    kapi_login_out_path, kapi_host, device_data.credentials.server_ip, kapi_auth,
                    device_data.access_token, kapi_content_type, kapi_content_json,
                    kapi_content_length, length, kapi_connection_status,
                    http_req->http_req_payload);
            break;

        case kHeartbeat:  // v1.3
            ESP_LOGI(TAG, "kHeartbeat");
            sprintf(http_req->http_request, "%s%s/%d %s%s %s%s %s%s",
                    kapi_heartbeat_path, mac2string(device_data.deviceUId),
                    kHeartbeat, kapi_HTTP_1_1, kapi_host, device_data.credentials.server_ip, kapi_auth,
                    device_data.access_token, kapi_connection_status);
            break;
        case KGetServerStatus:  // v1.3
            ESP_LOGI(TAG, "KGetServerStatus");
            sprintf(http_req->http_request, "%s%s/%d %s%s %s%s %s%s",
                    kapi_server_status, mac2string(device_data.deviceUId),
                    KGetServerStatus, kapi_HTTP_1_1, kapi_host, device_data.credentials.server_ip, kapi_auth,
                    device_data.access_token, kapi_connection_status);
            break;

        case kGetLastLoginRecord:  // v1.3

            ESP_LOGI(TAG, "kGetLastRecord");
            sprintf(http_req->http_request, "%s%s/%d %s%s %s%s %s%s",
                    kapi_kGetLastRecord_path, mac2string(device_data.deviceUId),
                    kGetLastLoginRecord, kapi_HTTP_1_1, kapi_host, device_data.credentials.server_ip, kapi_auth,
                    device_data.access_token, kapi_connection_status);
            break;
        case kGetRGBLedParamter:  // v1.3
            ESP_LOGI(TAG, "kGetRGBLedParamter");
            sprintf(http_req->http_request, "%s%s/%d %s%s %s%s %s%s",
                    kapi_get_rgb_paramter_path, mac2string(device_data.deviceUId),
                    kGetRGBLedParamter, kapi_HTTP_1_1, kapi_host, device_data.credentials.server_ip, kapi_auth,
                    device_data.access_token, kapi_connection_status);
            break;
        case kGetBuzzerParamter:  // v1.3
            ESP_LOGI(TAG, "kGetBuzzerParamter");
            sprintf(http_req->http_request, "%s%s/%d %s%s %s%s %s%s",
                    kapi_get_buzzer_parameter_path, mac2string(device_data.deviceUId),
                    kGetBuzzerParamter, kapi_HTTP_1_1, kapi_host, device_data.credentials.server_ip, kapi_auth,
                    device_data.access_token, kapi_connection_status);
            break;
        case kGetOrderNoOperationIdByDeviceId:
            ESP_LOGI(TAG, "kGetOrderNoOperationIdByDeviceId");
            sprintf(http_req->http_request, "%s%s/%d %s%s %s%s %s%s",
                    kapi_order_oper_id_path, mac2string(device_data.deviceUId),
                    kGetOrderNoOperationIdByDeviceId, kapi_HTTP_1_1, kapi_host,
                    device_data.credentials.server_ip, kapi_auth, device_data.access_token,
                    kapi_connection_status);
            break;
        case kSetRGBLedParameterFlag:  // v1.3
            ESP_LOGI(TAG, "kSetRGBLedParameterFlag");
            sprintf(http_req->http_request, "%s%s/%d  %s%s %s%s %s%s",
                    kapi_set_rgb_parameter_flag, mac2string(device_data.deviceUId),
                    device_data.is_rgb_parameter_set_required, kapi_HTTP_1_1, kapi_host, device_data.credentials.server_ip, kapi_auth,
                    device_data.access_token, kapi_connection_status);
            break;
        case kSetBuzzerParamterFlag:  // v1.3
            ESP_LOGI(TAG, "kSetBuzzerParamterFlag");
            sprintf(http_req->http_request, "%s%s/%d  %s%s %s%s %s%s",
                    kapi_set_buzzer_parameter_flag, mac2string(device_data.deviceUId),
                    device_data.is_buzzer_parameter_set_required, kapi_HTTP_1_1, kapi_host, device_data.credentials.server_ip, kapi_auth,
                    device_data.access_token, kapi_connection_status);
            break;
        case KSendEnergyParameter:  // v1.3
            ESP_LOGI(TAG, "KSendEnergyParameter");
            sprintf(http_req->http_request, "%s%s %s%s %s%s %s%s %d%s%s",
                    kapi_energy_parameter_path, kapi_host, device_data.credentials.server_ip, kapi_auth,
                    device_data.access_token, kapi_content_type, kapi_content_json,
                    kapi_content_length, length, kapi_connection_status,
                    http_req->http_req_payload);
            break;
        default:
            break;
    }
    return false;
}
