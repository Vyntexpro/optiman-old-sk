#ifndef TCP_CLIENT_READ_BTS_H_
#define TCP_CLIENT_READ_BTS_H_
#include "stdio.h"
#define HEADER_SIZE 387

/**
 * @brief Closes the socket connection.
 * 
 * @return int Returns 0 on success, -1 on failure.
 */
int SocketDrvCloseConnection();

/**
 * @brief Creates a new socket.
 * 
 * @return int Returns the socket file descriptor on success, -1 on failure.
 */
int SocketDrvCreate();

/**
 * @brief Sets the socket to non-blocking mode.
 * 
 * @return int Returns 0 on success, -1 on failure.
 */
int SocketDrvNonBlocking();

/**
 * @brief Connects the socket to a server.
 * 
 * @return int Returns 0 on success, -1 on failure.
 */
int SocketDrvConnect();

/**
 * @brief Sends data through the socket.
 * 
 * @param data The data to send.
 * @param size The size of the data to send.
 * @return int Returns the number of bytes sent on success, -1 on failure.
 */
int socketDrvSendData(char *data, size_t size);

/**
 * @brief Receives data from the socket.
 * 
 * @param data The buffer to store the received data.
 * @param size The maximum size of the data to receive.
 * @return int Returns the number of bytes received on success, -1 on failure.
 */
int SocketDrvRecvData(char *data, size_t size);

/**
 * @brief Sets the URI for the socket communication.
 * 
 * @return int Returns 0 on success, -1 on failure.
 */
int socketCommunicationSetUri(void);

/**
 * @brief Transfers a HTTP packet.
 * 
 * @param packet The packet to send.
 * @param packetSize The size of the packet.
 * @param readData The buffer to store the read data.
 * @return int Returns 0 on success, -1 on failure.
 */
int socketCommunicationTransfer(char *packet, int packetSize, char **readData);

/**
 * @brief Extracts the payload from the HTTP response.
 * 
 * @param response The HTTP response.
 * @param payloadBody The buffer to store the payload.
 * @param payloadBodySize The size of the payload buffer.
 * @return int Returns the length of the payload on success, -1 on failure.
 */
int socketCommunicationExtractResponseBody(char *response, char **payloadBody, int payloadBodySize);

/**
 * @brief Parses the Content-Length header and returns the data length.
 * 
 * @param response The HTTP response.
 * @return int Returns the length of the content on success, -1 on failure.
 */
int socketCommunicationExtractResponseBodyContentLength(char *response);

/**
 * @brief Extracts the status code from the HTTP response.
 * 
 * @param httpResponse The HTTP response.
 * @return int Returns the HTTP status code.
 */
int socketCommunicationExtractStatusCode(char *httpResponse);

/**
 * @brief Parses the received data and sends it to the corresponding node.
 *
 * This function extracts relevant information from the received data and performs the following actions:
 * 1. Checks if the server response is 200 (OK). If not, handles specific error cases and sets appropriate flags.
 * 2. Parses the received JSON data and extracts the deviceUId or username.
 * 3. Optionally logs the API data (excluding heartbeat) for monitoring purposes.
 * 4. Converts the deviceUId to MAC address format.
 * 5. Sends the recovered JSON data to the corresponding MAC device via the `my_node_mwifi_write` function.
 * 6. Deletes the JSON root object.
 *
 * The comments below describe the actions taken for specific scenarios:
 *
 * - Server Response is not 200: Handles different error cases based on the value of the "message" field in the JSON data.
 *
 * - Extracting deviceUId from JSON: Tries to extract the "deviceUId" field from the JSON data. If it is not present,
 *   attempts to extract the "username" field.
 *
 * - Debugging only: Extracts the API ID from the JSON data and logs the data if the API ID is not kHeartbeat.
 *
 * @param data The received data to be parsed and sent to the node.
 */
void parse_data_and_send_to_node(char *data);

/**
 * @brief Frees the allocated buffer.
 * 
 * @param buffer The buffer to free.
 */
void socketCommunicationFreeBuffer(char *buffer);

/**
 * @brief Extracts JSON data from the buffer.
 * 
 * @param buffer The buffer containing the JSON data.
 */
void socketCommunicationExtractJsonData(char *buffer);

#endif
