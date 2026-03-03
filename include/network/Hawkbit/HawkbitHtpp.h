#ifndef HAWKBIT_HTTP_H_
#define HAWKBIT_HTTP_H_

/**
 * @brief Performs an HTTP GET request to a specified URL.
 *
 * This function sends an HTTP GET request to the specified URL and retrieves the response data into a buffer.
 *
 * @param URL                 The URL to send the GET request to.
 * @param buffer              Pointer to the buffer where the response data will be stored.
 * @param buffer_size         The size of the buffer in bytes.
 * @param authentication_token authentication token to be included in the request headers.
 *
 * @return A boolean value indicating the success of the GET request. Returns true if the request was successful,
 *         false otherwise.
 *
 * @note The buffer is expected to be pre-allocated by the caller with a size of at least `buffer_size` bytes.
 *       The function will overwrite the buffer contents with the response data.
 * @note This function internally uses ESP-IDF's ESP_LOGI macro to log the GET URL with the tag specified in the
 *       `TAG` variable.
 */
bool HttpGet(char *URL, char *buffer, int buffer_size, char *authetication_token);

/**
 * @brief Performs an HTTP POST request to a specified URL.
 *
 * This function sends an HTTP POST request to the specified URL with the provided payload data and retrieves
 * the response data into a buffer.
 *
 * @param URL                 The URL to send the POST request to.
 * @param buffer              Pointer to the buffer where the response data will be stored.
 * @param buffer_size         The size of the buffer in bytes.
 * @param authentication_token Optional authentication token to be included in the request headers.
 *
 * @return A boolean value indicating the success of the POST request. Returns true if the request was successful,
 *         false otherwise.
 *
 * @note The buffer is expected to be pre-allocated by the caller with a size of at least `buffer_size` bytes.
 *       The function will overwrite the buffer contents with the response data.
 * @note This function internally uses ESP-IDF's ESP_LOGI macro to log the POST URL with the tag specified in the
 *       `TAG` variable.
 * @note If the macro HAWKBIT_AUTHENTICATION is defined, the provided `authentication_token` will be included in the
 *       request headers with the "Authorization" field.
 */
bool HttpPost(char *URL, char *buffer, int buffer_size, char *authetication_token);

#endif  // HAWKBIT_HTTP_H_