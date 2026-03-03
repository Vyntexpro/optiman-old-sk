#ifndef NODE_DEV_READ_BTS_H_
#define NODE_DEV_READ_BTS_H_

#include "main.h"
#include "mesh/mesh_definitions.h"
#include "network_definitions.h"
#include "cJSON.h"

typedef struct
{
    cJSON *json_root;
    cJSON *api;
    cJSON *accessToken;
    cJSON *offlineBackupStatus;
    cJSON *scanCardUID;
    cJSON *cardType;
    cJSON *response;
    cJSON *deviceUId;
    cJSON *deviceDashBoardControlStatus;
    cJSON *machCurrId;
    // ----------------------
    cJSON *lcdbrightnessCtrl;
    cJSON *onOffCtrl;

    cJSON *setBuzzer;
    cJSON *setRGBColor;

    cJSON *setInitalCurrent;
    cJSON *setMaximumCurrent;

    cJSON *userSNO;
    cJSON *machineId;
    cJSON *ledType;
    cJSON *rgbFreq;
    cJSON *rgbDuration;
    cJSON *rgbBrightness;
    cJSON *buzzerFreq;
    cJSON *buzzerDuration;
    cJSON *opId;
    cJSON *orderId;
    cJSON *needleTime;
    cJSON *bundleSize;
    cJSON *earning;
    cJSON *unitProduce;
    cJSON *currentTimeDate;

    char cardType_arr[16];
    int cardId[CARD_ID_SIZE];
    uint8_t temp_cardId[CARD_ID_SIZE];
    uint8_t lastLoggedInDevice[DEVICE_ID_SIZE];
    uint8_t apiId;
    int resp;
} node_read_json_data_t;

/**
 * @brief Consumes the HTTP payload received from the server and performs corresponding actions.
 *
 * This function parses the HTTP payload and extracts relevant information to determine the
 * appropriate action to be taken based on the API ID. The function switches on the API ID and
 * executes the corresponding API-specific functions or actions.
 *
 * The comments below explain the actions taken for each API ID:
 *
 * - kSessionToken: Retrieves the access token for the session.
 *
 * - kScanCard: Performs actions related to scanning a card, such as login, processing, or unit card.
 *
 * - kProcessCardOut: [Currently commented out] Performs actions related to processing a card out.
 *
 * - kLoginCardOut: Performs actions related to logging out a card.
 *
 * - kHeartbeat: Checks the heartbeat response.
 *
 * - kGetOrderNoOperationIdByDeviceId: Retrieves the order number and operation ID by device ID.
 *
 * - kHttpErrorResponse: Handles HTTP error responses. If the response code is not 999, it sets the
 *   LED and buzzer flag to indicate an invalid response.
 *
 * - kGetLastLoginRecord: Performs actions related to retrieving the last login record.
 *
 * @param payload Pointer to the node_read_t structure containing the HTTP response payload.
 * @return        True if the payload is consumed successfully and the corresponding action is performed,
 *                false otherwise.
 */
bool consume_http_payload(node_read_t *payload);


#endif  //NODE_DEV_READ_BTS_H_