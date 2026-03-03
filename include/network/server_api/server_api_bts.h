#ifndef SERVER_API_BTS_H_
#define SERVER_API_BTS_H_

#include "network_definitions.h"

/**
 * @brief Constructs the HTTP request based on the API ID and payload.
 *
 * This function generates the HTTP request string by formatting the request components
 * such as the API path, host, IP, authentication, access token, content type, content length,
 * and payload. The specific request components depend on the API ID.
 *
 * The comments below describe the actions taken for each API ID:
 *
 * - kNone: No specific action is taken for this API ID.
 *
 * - kSessionToken: Constructs the HTTP request for obtaining a session token.
 *
 * - kScanCard: Constructs the HTTP request for scanning a card, including the necessary authentication
 *   and access token.
 *
 * - kProcessCardOut: Constructs the HTTP request for processing a card out, including the necessary
 *   authentication and access token.
 *
 * - kLoginCardOut: Constructs the HTTP request for logging out a card, including the necessary
 *   authentication and access token.
 *
 * - kHeartbeat: Constructs the HTTP request for performing a heartbeat operation, including the necessary
 *   authentication and access token.
 *
 * - kGetLastLoginRecord: [Not implemented yet] Constructs the HTTP request for retrieving the last login record,
 *   including the necessary authentication and access token.
 *
 * - kGetOrderNoOperationIdByDeviceId: Constructs the HTTP request for retrieving the order number and operation ID
 *   by device ID, including the necessary authentication and access token.
 *
 * @param http_req Pointer to the node_write_t structure containing the API ID and payload.
 * @return         Always returns false.
 */
bool make_http_request(node_write_t *http_req);


#endif