#include "tcp/tcp_client_read_bts.h"
#include "http_parser_wrapper.h"
#include "mesh/mesh_definitions.h"
#include "network_definitions.h"
#include "queues.h"
#include "sdkconfig.h"
#include "tcp/tcp_definitions.h"
#include "semaphore_mutex.h"


#include <stddef.h>
#include <string.h>

// system
#include "errno.h"
#include "esp_event.h"
#include "esp_system.h"
#include "esp_log.h"

// freertos
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

#include "netdb.h"
#include "sys/socket.h"
#define INVALID_SOCK    -1
#define YIELD_TO_ALL_MS 50

struct addrinfo *address_info = NULL;
int sock                      = INVALID_SOCK;
struct addrinfo hints;
static const char *TAG        = "TCP READ BTS:";
static const char *kStatus_ok = "HTTP/1.1 200";
// static const char *kHttp_1_1  = "HTTP/1.1 ";
static bool buzzerFlag = false;

/**
 * @brief Attempts to receive data from the socket.
 * 
 * @param tag A tag to identify the operation.
 * @param sock The socket file descriptor.
 * @param data The buffer to store the received data.
 * @param max_len The maximum length of the data to receive.
 * @return int Returns the number of bytes received on success, -1 on failure.
 */
static int SocketDrvTryReceive(const char *tag, const int sock, char *data, size_t max_len);

/**
 * @brief Sends data through the socket.
 * 
 * @param tag A tag to identify the operation.
 * @param sock The socket file descriptor.
 * @param data The data to send.
 * @param len The length of the data to send.
 * @return int Returns the number of bytes sent on success, -1 on failure.
 */
static int SocketDrvSendData(const char *tag, const int sock, const char *data, const size_t len);

void my_node_mwifi_write(char *payload, uint8_t dest_addr[])
{
    xQueueSendToBack(Q_node_tcp_read, payload, portMAX_DELAY);  // TODO no mesh add
}

bool get_substring_btwn_2_char(char *dest, const char *src, char first_char, char second_char, uint8_t include_char_too)
{
    uint16_t i          = HEADER_SIZE;
    uint16_t first_loc  = 0;
    uint16_t second_loc = 0;
    bool isStringFound  = false;
    uint8_t char_count  = 0;

    while (i < JSON_DATA_RECOVERED)
    {
        if (src[i] == first_char)
        {
            char_count++;
            if (char_count == 1)
            {
                first_loc = i + (include_char_too ? 0 : 1);
            }
        }
        else if (src[i] == second_char)
        {
            char_count--;
            if (char_count == 0)
            {
                second_loc    = i - (include_char_too ? 0 : 1);
                isStringFound = true;
                break;
            }
        }
        i++;
    }

    if (isStringFound)
    {
        uint16_t substring_length = second_loc - first_loc + 1;
        memcpy(dest, &src[first_loc], substring_length);
        dest[substring_length] = '\0';
        return true;
    }
    else
    {
        dest[0] = '\0';  // Set an empty string in dest if substring not found
        return false;
    }
}
void parse_data_and_send_to_node(char *data)
{
    cJSON *json_root = NULL;
    cJSON *deviceUId = NULL;
    cJSON *api       = NULL;
    cJSON *message   = NULL;
    uint8_t mac[6]   = {0};
    bool buzzerFlag  = false;

    // Parse the JSON data
    json_root = cJSON_Parse(data);
    if (json_root == NULL)
    {
        ESP_LOGE(TAG, "DATA RECOVERED is not JSON \r\n");
        return;
    }

    // Check for the presence of a "message" field
    message = cJSON_GetObjectItem(json_root, "message");
    if (message && cJSON_IsString(message))
    {
        ESP_LOGE(TAG, "=========================== HTTP Exception Message Get From the Server =========================== \n");
        ESP_LOGE("", "========================================= message : %s =======================================\n", message->valuestring);

        if (strcmp(message->valuestring, "Device not assigned to any machine.") == 0)
        {
            device_data.lcd_msg_flag = DEVICE_NOT_ATTACHED;
            device_data.rgb_led_flag = DEVICE_UNASSIGNED_FLAG;
        }
        else if ((strcmp(message->valuestring, "No value present") == 0) || (strcmp(message->valuestring, "Invalid username or password.") == 0))
        {
            device_data.rgb_led_flag = DEVICE_UNREGISTERED_FLAG;
            device_data.lcd_msg_flag = UNREGISTERED_DEVICE;
        }
        else if (strcmp(message->valuestring, "Another Device Login") == 0)
        {
            device_data.rgb_led_flag = ERROR_SCAN_FLAG;
            device_data.lcd_msg_flag = INVALID_LOGIN;
            buzzerFlag               = true;
        }
        else if (strcmp(message->valuestring, "Already completed") == 0)
        {
            device_data.lcd_msg_flag = ALREADY_COMPLETED;
            device_data.rgb_led_flag = ERROR_SCAN_FLAG;
            buzzerFlag               = true;
        }
        else if (strcmp(message->valuestring, "Bundle not activated") == 0)
        {
            device_data.lcd_msg_flag = BUNDLE_NOT_ACTIVATED;
            device_data.rgb_led_flag = ERROR_SCAN_FLAG;
            buzzerFlag               = true;
        }
        else if (strcmp(message->valuestring, "Bundle card not found") == 0)
        {
            device_data.rgb_led_flag = ERROR_SCAN_FLAG;
            device_data.lcd_msg_flag = BUNDLE_CARD_NOT_FOUND;
            buzzerFlag               = true;
        }
        else if (strcmp(message->valuestring, "Card not allowed") == 0)
        {
            device_data.lcd_msg_flag = CARD_NOT_ALLOWED;
            device_data.rgb_led_flag = ERROR_SCAN_FLAG;
            buzzerFlag               = true;
        }
        else if (strcmp(message->valuestring, "User validity expired") == 0)
        {
            device_data.lcd_msg_flag = USER_VALIDITY_EXPIRED;
            device_data.rgb_led_flag = ERROR_SCAN_FLAG;
            buzzerFlag               = true;
        }
        else if (strcmp(message->valuestring, "Duplicate Card") == 0)
        {
            device_data.lcd_msg_flag = DUPLICATE_CARD_SCANNED;
            device_data.rgb_led_flag = ERROR_SCAN_FLAG;
            buzzerFlag               = true;
        }
        else if (strcmp(message->valuestring, "Previous Operation Required") == 0)
        {
            device_data.lcd_msg_flag = PREVIOUS_OPERATION_REQUIRED;
            device_data.rgb_led_flag = ERROR_SCAN_FLAG;
            buzzerFlag               = true;
        }
        else if (strcmp(message->valuestring, "User already login") == 0)
        {
            device_data.lcd_msg_flag = USER_ALREADY_LOGIN;
            device_data.rgb_led_flag = ERROR_SCAN_FLAG;
            buzzerFlag               = true;
        }
        else if (strcmp(message->valuestring, "Login first") == 0)
        {
            device_data.lcd_msg_flag = LOGIN_FIRST;
            device_data.rgb_led_flag = ERROR_SCAN_FLAG;
            buzzerFlag               = true;
        }
        else if (strcmp(message->valuestring, "User inactive") == 0)
        {
            device_data.lcd_msg_flag = USER_INACTIVE;
            device_data.rgb_led_flag = ERROR_SCAN_FLAG;
            buzzerFlag               = true;
        }
        else if (strcmp(message->valuestring, "session expired") == 0)
        {
            device_data.rgb_led_flag             = ERROR_SCAN_FLAG;
            device_data.is_access_token_received = false;
            memset(device_data.access_token, 0, ACCESS_TOKEN_SIZE);
        }
        else if (strcmp(message->valuestring, "Offline Mode") == 0)
        {
            device_data.is_socket_connected = false;
            device_data.lcd_msg_flag        = OFFLINE_MODE_ENABLED;
        }
        else
        {
            txt_display(message->valuestring);
        }

        if (buzzerFlag)
        {
            xTaskNotifyGive(xBuzzerTask);
            buzzerFlag = false;
        }

        cJSON_Delete(json_root);
        return;
    }
    ESP_LOGI(TAG, "=========================== HTTP Response Payload Get from the Server =========================== \n");
    ESP_LOGI("", "%s\r\n", data);

    // Extracting deviceUId from JSON
    deviceUId = cJSON_GetObjectItem(json_root, "deviceUId");
    if (deviceUId == NULL)
    {
        deviceUId = cJSON_GetObjectItem(json_root, "username");
    }

    // Debugging: Log the API ID if present
    api = cJSON_GetObjectItem(json_root, "api");
    if (api != NULL)
    {
        int apiId = cJSON_GetNumberValue(api);
        if (apiId != kHeartbeat)
        {
            // ESP_LOGI(TAG, "%s", data);
        }
    }

    // Parse the MAC address from deviceUId using intermediate array of unsigned int
    if (deviceUId && cJSON_IsString(deviceUId))
    {
        unsigned int mac_int[6];
        sscanf(deviceUId->valuestring, MACSTR, &mac_int[0], &mac_int[1], &mac_int[2], &mac_int[3], &mac_int[4], &mac_int[5]);
        for (int i = 0; i < 6; i++)
        {
            mac[i] = (uint8_t)mac_int[i];
        }
    }

    // Send JSON data to the respective MAC device
    my_node_mwifi_write(data, mac);

    cJSON_Delete(json_root);
}


//!
static void SocketDrvErrorLogs(const char *tag, const int sock, const int err, const char *message)
{
    ESP_LOGE(TAG, "[sock=%d]: %s\n"
                  "error=%d: %s",
             sock, message, err, strerror(err));
}
int SocketDrvCloseConnection()
{
    // Clean up
    if (sock < 0)
    {
        return -1;
    }
    close(sock);
    sock = -1;                 // Invalidate the socket after closing
    if (address_info != NULL)  // Check if address_info is not NULL
    {
        freeaddrinfo(address_info);
        address_info = NULL;  // Invalidate the pointer after freeing
    }
    return 0;
}
int SocketDrvCreate()
{
    // Creating client's socket
    sock = socket(address_info->ai_family, address_info->ai_socktype, address_info->ai_protocol);
    if (sock < 0)
    {
        SocketDrvErrorLogs(TAG, sock, errno, "Unable to create socket");
        // Clean up and return if error
        freeaddrinfo(address_info);
        return -1;
    }
    ESP_LOGI(TAG, "Socket created, connecting to");
    return 0;
}
int SocketDrvNonBlocking()
{
    // Marking the socket as non - blocking
    int flags = fcntl(sock, F_GETFL);
    if (flags < 0 || (fcntl(sock, F_SETFL, flags | O_NONBLOCK) < 0))
    {
        SocketDrvErrorLogs(TAG, sock, errno, "Unable to set socket non-blocking");
        // Clean up and return if error
        SocketDrvCloseConnection();
        return -1;
    }
    return 0;
}
int SocketDrvConnect()
{
    struct timeval timeout;
    timeout.tv_sec  = 5000 / 1000;
    timeout.tv_usec = 0;

    if (setsockopt(sock, SOL_SOCKET, SO_SNDTIMEO, (char *)&timeout, sizeof(timeout)) < 0)
    {
        SocketDrvErrorLogs(TAG, sock, errno, "Error when getting socket error using getsockopt()");
        // Clean up and return if error
        SocketDrvCloseConnection();
        return -1;
    }
    if (setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (char *)&timeout, sizeof(timeout)) < 0)
    {
        SocketDrvErrorLogs(TAG, sock, errno, "Error when getting socket error using getsockopt()");
        // Clean up and return if error
        SocketDrvCloseConnection();
        return -1;
    }
    if (connect(sock, address_info->ai_addr, address_info->ai_addrlen) != 0)
    {
        if (errno != EINPROGRESS)
        {
            SocketDrvErrorLogs(TAG, sock, errno, "Socket is unable to connect");
            // Clean up and return if error
            SocketDrvCloseConnection();
            return -1;
        }

        ESP_LOGD(TAG, "connection in progress");

        fd_set read_fds, write_fds;
        FD_ZERO(&read_fds);
        FD_ZERO(&write_fds);
        FD_SET(sock, &read_fds);
        FD_SET(sock, &write_fds);
        // Connection in progress -> have to wait until the connecting socket is marked as writable, i.e. connection completes
        int res = select(sock + 1, &read_fds, &write_fds, NULL, &timeout);
        if (res < 0)
        {
            SocketDrvErrorLogs(TAG, sock, errno, "Error during connection: select for socket to be writable");
            // Clean up and return if error
            SocketDrvCloseConnection();
            return -1;
        }
        else if (res == 0)
        {
            SocketDrvErrorLogs(TAG, sock, errno, "Connection timeout: select for socket to be writable");
            // Clean up and return if error
            SocketDrvCloseConnection();
            return -1;
        }
        socklen_t len = sizeof(int);
    }
    return 0;
}
static int SocketDrvTryReceive(const char *tag, const int sock, char *data, size_t max_len)
{
    int len = recv(sock, data, max_len, 0);
    if (len < 0)
    {
        if (errno == EINPROGRESS || errno == EAGAIN || errno == EWOULDBLOCK)
        {
            return 0;  // Not an error
        }
        if (errno == ENOTCONN)
        {
            ESP_LOGW(tag, "[sock=%d]: Connection closed", sock);
            return -2;  // Socket has been disconnected
        }
        SocketDrvErrorLogs(tag, sock, errno, "Error occurred during receiving");
        return -1;
    }
    return len;
}
static int SocketDrvSendData(const char *tag, const int sock, const char *data, const size_t len)
{
    int to_write       = len;
    int timeoutCounter = 0;
    int written        = 0;
    while (to_write > 0)
    {
        written = send(sock, data + (len - to_write), to_write, 0);
        if (written < 0 && errno != EINPROGRESS && errno != EAGAIN && errno != EWOULDBLOCK)
        {
            SocketDrvErrorLogs(tag, sock, errno, "Error occurred during sending");
            return -1;
        }
        to_write -= written;
        timeoutCounter++;
        if (timeoutCounter >= 100)
        {
            timeoutCounter = 0;
            written        = 0;
            printf("Send loop break\n");
            break;
        }
        printf("Send length %d \n", written);
        // vTaskDelay(pdMS_TO_TICKS(YIELD_TO_ALL_MS));
    }

    return written;
}
int socketDrvSendData(char *data, size_t size)
{
    ESP_LOGI(TAG, "Client sends data to the server...");

    int len = SocketDrvSendData(TAG, sock, data, size);
    if (len < 0)
    {
        ESP_LOGE(TAG, "Error occurred during Sending Data");
        // Clean up and return if error
        SocketDrvCloseConnection();
        return -1;
    }

    return 0;
}

int SocketDrvRecvData(char *data, size_t size)
{
    // Keep receiving until we have a reply
    ESP_LOGI(TAG, "packet set size :%d", size);
    int len            = 0;
    int timeoutCounter = 0;
    int ret            = -1;
    do
    {
        len = SocketDrvTryReceive(TAG, sock, data, size);
        if (len < 0)
        {
            ESP_LOGE(TAG, "Error occurred during SocketDrvTryReceive");
            // Clean up and return if error
            SocketDrvCloseConnection();
            return -1;
        }
        vTaskDelay(pdMS_TO_TICKS(YIELD_TO_ALL_MS));
        timeoutCounter++;
        if (timeoutCounter >= 50)
        {
            timeoutCounter = 0;
            ret            = -1;
            break;
        }
        else
        {
            ret = 0;
        }
        // printf("reading len = %d \n", len);
    } while (len == 0);

    if (ret == 0)
    {
        return 0;
    }

    return 0;
}
/**
 * @brief Free the Buffer
 * 
 * @param buffer 
 */
void socketCommunicationFreeBuffer(char *buffer)
{
    if (buffer != NULL)
    {
        free(buffer);
    }
}
/**
 * @brief Set SocketURI
 * 
 * @return int 
 */
int socketCommunicationSetUri(void)
{
    memset(&hints, 0, sizeof(hints));  // Initialize hints structure to all zeros
    hints.ai_socktype = SOCK_STREAM;
    int res           = getaddrinfo(device_data.credentials.server_ip, "8081", &hints, &address_info);
    if (res != 0 || address_info == NULL)
    {
        ESP_LOGE(TAG, "couldn't get hostname for `192.178.24.196` getaddrinfo() returns %d, addrinfo=%p", res, address_info);
        // Clean up and return if error
        if (address_info != NULL)
        {
            freeaddrinfo(address_info);
        }
        return -1;
    }
    return 0;
}
void handle_request_lost()
{
    ESP_LOGI(TAG, "Handel Request lost initiated");
    if ((device_data.login_status == LOGIN_STATUS) && (node_write.apiId == kScanCard))
    {
        if (CheckCRC())
        {
            SaveHistoryDataToFram(device_data.card_data.currScannedCard, &device_data.unix_time);
            ESP_LOGI(TAG, "DATA IS SAVED TO FRAM %d", fram_config.pending_event);
            device_data.lcd_msg_flag = MSG_SAVE_CARD_FRAM;
            device_data.rgb_led_flag = SAVED_IN_FRAM;
            xTaskNotifyGive(xBuzzerTask);
            vTaskDelay(pdMS_TO_TICKS(1100));
        }
        else
        {
            ESP_LOGE(TAG, "No FRAM is present");
        }
    }
}
// Function to construct HTTP packet
int socketCommunicationTransfer(char *packet, int packetSize, char **readData)
{
    vTaskDelay(pdMS_TO_TICKS(100));
    int statusCode   = 0;
    int checkCount   = (int)device_data.energy_parameter.power;
    int delaySOC     = (int)device_data.energy_parameter.volts;
    char *readPacket = NULL;

    if (socketCommunicationSetUri() != -1)
    {
        ESP_LOGI(TAG, "socketCommunicationSetUri():ok");
        // sending data to socket
        if (SocketDrvCreate() != -1)

        {
            ESP_LOGI(TAG, "SocketDrvCreate():ok");
            if (SocketDrvNonBlocking() != -1)
            {
                ESP_LOGI(TAG, "SocketDrvNonBlocking():ok");
                if (SocketDrvConnect() != -1)
                {
                    ESP_LOGI(TAG, "SocketDrvConnect():ok");
                    socketDrvSendData(packet, packetSize);
                    // Allocate memory for readPacket
                    while (checkCount != 0)
                    {

                        readPacket = (char *)malloc(2000);
                        if (readPacket == NULL)
                        {
                            printf("Memory allocation failed\n");
                            SocketDrvCloseConnection();
                            checkCount = 0;
                            goto END_STATE;
                        }
                        ESP_LOGI("TEST:", "try number %d \n", checkCount);
                        memset(readPacket, 0, 2000);
                        SocketDrvRecvData(readPacket, 2000);
                        ESP_LOGD("SOCKET:", "Read Packet %s \n", readPacket);
                        // Free any previously allocated *readData buffer
                        if (*readData != NULL)
                        {
                            socketCommunicationFreeBuffer(*readData);
                            *readData = NULL;
                        }

                        // Read the status code
                        statusCode = socketCommunicationExtractStatusCode(readPacket);

                        if (statusCode != 0)
                        {
                            if (statusCode == 200)
                            {
                                device_data.is_socket_connected = true;
                            }
                            int contentLength = 0;  // Initialize contentLength if needed
                            int length        = socketCommunicationExtractResponseBody(readPacket, readData, contentLength);
                            if (length != 0)
                            {
                                if (*readData != NULL)
                                {
                                    printf("length %d, code %d \n", length, statusCode);
                                    socketCommunicationFreeBuffer(readPacket);
                                    SocketDrvCloseConnection();
                                    return statusCode;
                                }
                            }
                            else
                            {
                                printf("May be head request but status code is %d \n", statusCode);
                                socketCommunicationFreeBuffer(readPacket);
                                SocketDrvCloseConnection();
                                return statusCode;
                            }
                        }
                        else
                        {

                            device_data.is_socket_connected = false;
                        }

                        socketCommunicationFreeBuffer(readPacket);
                        readPacket = NULL;
                        checkCount--;
                        vTaskDelay(pdMS_TO_TICKS(delaySOC));
                        device_data.lcd_msg_flag = MSG_WAITING;
                        printf("status code %d checkcount  %d \n", statusCode, checkCount);
                        if (checkCount == 0)
                        {
                            // device_data.is_wifi_reinit_required = true;
                            device_data.is_socket_connected = false;
                        }
                    }  // end of while loop
                }
                else
                {
                    // device_data.is_wifi_reinit_required = true;
                    device_data.is_socket_connected = false;
                }
            }
            else
            {
                device_data.is_socket_connected = false;
            }
        }
        else
        {
            device_data.is_socket_connected = false;
        }
    }
END_STATE:
    if (readPacket != NULL)
    {
        socketCommunicationFreeBuffer(readPacket);
    }
    SocketDrvCloseConnection();
    printf("checkcount %d \n", checkCount);
    if (device_data.is_socket_connected == false)
    {
        handle_request_lost();
    }
    return statusCode;
}
// Function to extract payload from HTTP response
int socketCommunicationExtractResponseBody(char *response, char **payloadBody, int payloadBodySize)
{
    const char *doubleCRLF = "\r\n\r\n";  // Indicates end of HTTP headers
    char *payloadStart     = strstr(response, doubleCRLF);
    if (payloadStart == NULL)
    {
        printf("Payload not found in HTTP response\n");
        return 0;  // Error code for payload not found
    }
    // // Move past the double CRLF to get to the payload
    payloadStart += strlen(doubleCRLF);

    // // Calculate the length of the payload
    int payloadLength = strlen(payloadStart);
    socketCommunicationExtractJsonData(payloadStart);
    // // Allocate memory for the payload
    *payloadBody = (char *)malloc(payloadLength + 1);  // +1 for null terminator

    if (*payloadBody == NULL)
    {
        printf("Memory allocation failed\n");
        return 0;  // Error code for memory allocation failure
    }
    memset(*payloadBody, 0, payloadLength + 1);
    memcpy(*payloadBody, payloadStart, payloadLength);
    (*payloadBody)[payloadLength] = '\0';  // Null-terminate the payload

    return payloadLength;  // Success
}

// Function to parse Content-Length header and return data length
int socketCommunicationExtractResponseBodyContentLength(char *response)
{
    const char *contentLengthTag   = "content-length: ";
    const char *contentLengthStart = strstr(response, contentLengthTag);
    if (contentLengthStart == NULL)
    {
        printf("Content-Length header not found\n");
        return -1;  // Content-Length header not found
    }

    // Move to the beginning of the value
    contentLengthStart += strlen(contentLengthTag);

    // Find the end of the value (up to '\r' or '\n')
    const char *contentLengthEnd = strpbrk(contentLengthStart, "\r\n");
    if (contentLengthEnd == NULL)
    {
        printf("Invalid Content-Length header format\n");
        return -1;  // Invalid Content-Length header format
    }

    // Calculate the length of the content
    int contentLength = atoi(contentLengthStart);

    return contentLength;
}


// Function to extract status code from HTTP response
int socketCommunicationExtractStatusCode(char *httpResponse)
{
    // Find the first space after the HTTP version
    const char *space1 = strchr(httpResponse, ' ');
    if (space1 == NULL)
    {
        printf("Invalid HTTP response format\n");
        return 0;
    }

    // Move to the character after the first space
    const char *statusStart = space1 + 1;

    // Find the next space after the status code
    const char *space2 = strchr(statusStart, ' ');
    if (space2 == NULL)
    {
        printf("Invalid HTTP response format\n");
        return 0;
    }

    // Calculate the length of the status code string
    int statusCodeLength = space2 - statusStart;

    // Extract the status code string
    char statusCodeStr[4];  // Assuming status code is at most 3 digits
    strncpy(statusCodeStr, statusStart, statusCodeLength);
    statusCodeStr[statusCodeLength] = '\0';

    // Convert the status code string to an integer
    int statusCode = atoi(statusCodeStr);

    // Check if the status code is valid (between 100 and 599)
    if (statusCode < 100 || statusCode > 599)
    {
        printf("Invalid status code: %d\n", statusCode);
        return 0;
    }

    return statusCode;
}

void socketCommunicationExtractJsonData(char *buffer)
{
    const char *startBracket = strchr(buffer, '[');
    const char *startBrace   = strchr(buffer, '{');

    const char *start;
    if (startBracket == NULL)
    {
        start = startBrace;
        if (start == NULL)
        {
            return;  // No JSON data found
        }
    }
    else
    {
        if (startBrace != NULL && startBrace < startBracket)
        {
            start = startBrace;
        }
        else
        {
            start = startBracket;
        }
    }

    const char *end = start;
    if (*start == '[')
    {
        int bracketCount = 1;
        while (*end != '\0' && bracketCount > 0)
        {
            if (*end == '[')
            {
                bracketCount++;
            }
            else if (*end == ']')
            {
                bracketCount--;
            }
            end++;
        }
    }
    else
    {
        int braceCount = 1;
        while (*end != '\0' && braceCount > 0)
        {
            if (*end == '{')
            {
                braceCount++;
            }
            else if (*end == '}')
            {
                braceCount--;
            }
            end++;
        }
    }

    if (end == NULL)
    {
        return;  // Invalid JSON data
    }

    size_t jsonLength = end - start;
    memmove(buffer, start, jsonLength);
    buffer[jsonLength] = '\0';
}