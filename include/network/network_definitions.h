#ifndef NETWORK_DEFINITIONS_H_
#define NETWORK_DEFINITIONS_H_

#include "main.h"
#include "sdkconfig.h"

#define HTTP_REQ_SIZE          700
#define HTTP_RESP_PAYLOAD_SIZE 1024 * 2


typedef enum
{
    kNone,
    kSessionToken,            //POST /api/user/login
    kScanCard,                //PUT /api/scanCard/scanCard
    kProcessCardOut,          //PUT /api/scanCard/processCardOut
    kLoginCardOut,            //PUT /api/scanCard/loginCardOut
    kHeartbeat,               //GET /api/device/updateDeviceStatusActive/" MACSTR "
    kGetLastLoginRecord,      //GET /api/device/checkOperatorLoginStatusOnDevice/" MACSTR"
    kGetRGBLedParamter,       //GET /api/device-color/device/" MACSTR"
    kGetBuzzerParamter,       //GET /api/device-buzzer/device/" MACSTR"
    kSetRGBLedParameterFlag,  //PUT /api/device/update-color-flag/{mac}/{flag}
    kSetBuzzerParamterFlag,   //PUT /api/device/update-buzzer-flag/{mac}/{flag}
    KSendEnergyParameter,     //POST /api/machine-energy/
    KGetServerStatus,         //GET//api/device/check-offline-mode
    kGetOrderNoOperationIdByDeviceId,

    kHttpErrorResponse,   // This is not an API but api response on http request error
    kHttpRequestTimeout,  // This is not an API but api response on timeout
    kMax
} api_t;


typedef struct
{
    api_t apiId;
    char *http_req_payload;            //pointer to subset of json packet from *node_payload
    char http_request[HTTP_REQ_SIZE];  //http request

} node_write_t;

typedef struct
{
    api_t apiId;
    char *http_resp_payload_ptr;
    char http_resp_payload[HTTP_RESP_PAYLOAD_SIZE];
} node_read_t;

extern node_write_t node_write;
extern node_read_t node_read;

#endif  //NETWORK_DEFINITIONS_H_