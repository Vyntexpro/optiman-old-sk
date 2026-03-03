#ifndef HAWKBIT_JSON_H_
#define HAWKBIT_JSON_H_
// STD BOOL Library
#include <stdbool.h>
/**
 * @brief Performs a Hawkbit polling operation.
 *
 * This function performs a Hawkbit polling operation by sending an HTTP GET request to the Hawkbit server
 * using the specified URL and authentication token. The response data is stored in the `http_output_buffer`.
 * The function then checks if a deployment is available by calling the `CheckDeploymentAvailable()` function.
 * The result of the deployment availability check is returned.
 *
 * @return An integer value indicating the result of the deployment availability check. Returns a non-zero value
 *         if a deployment is available, and zero otherwise.
 *
 * @note The `hawkbit` struct is assumed to be defined and contains the necessary information for Hawkbit
 *       communication, such as the Hawkbit URL, authentication token, and the HTTP output buffer.
 * @note The `HTTP_INPUT_BUFFER_SIZE` is assumed to be defined with the appropriate buffer size for the HTTP response.
 * @note The function `CheckDeploymentAvailable()` is assumed to be defined elsewhere in the code.
 * @note This function internally uses the `HttpGet()` function to send the HTTP GET request to the Hawkbit server.
 * @note The result of the deployment availability check is returned as the function's return value.
 */
int HawkbitPolling();
/**
 * @brief Checks if a deployment is available in the Hawkbit server response.
 *
 * This function parses the Hawkbit server response stored in the `hawkbit.http_output_buffer` and checks if a
 * deployment is available based on the presence of certain JSON objects and their values.
 *
 * @return An integer value indicating the availability of a deployment:
 *         - Returns 1 if a deployment is available.
 *         - Returns 0 if a deployment is not available.
 *         - Returns 2 if the server response does not contain the necessary JSON objects.
 *
 * @note This function assumes that the `hawkbit.http_output_buffer` contains a valid JSON response from the
 *       Hawkbit server.
 */
void GetBaseDeployment();
/**
 * @brief Retrieves the deployment link and artifact information from the Hawkbit server response.
 *
 * This function parses the Hawkbit server response stored in the `hawkbit.http_output_buffer` and retrieves
 * the deployment link and the download URL of the first artifact.
 *
 * @note The function assumes that the `hawkbit.http_output_buffer` contains a valid JSON response from the Hawkbit server.
 *       It populates the `hawkbit.deployment_id` and `hawkbit.artifact_link` variables with the corresponding values.
 */
void GetDeploymentLink();
/**
 * @brief Sends feedback to the Hawkbit server.
 *
 * This function sends feedback to the Hawkbit server by performing an HTTP POST request with the feedback data.
 * It calls the `FeedBackObj()` and `FeedBackUrl()` functions to prepare the feedback object and URL respectively.
 * The HTTP POST request is retried until it succeeds or an error occurs.
 *
 * @note This function assumes that the necessary feedback data is properly set up before calling this function,
 *       including the Hawkbit feed back URL, the HTTP input buffer with the feedback data, and the Hawkbit
 *       authentication token.
 */
void SendFeedBack();
/**
 * @brief Retrieves the sleep time from the Hawkbit server response and converts it to a UNIX timestamp.
 *
 * This function retrieves the sleep time from the `hawkbit_sleep_str` variable, which is a string representation
 * of the sleep time received from the Hawkbit server. It combines the sleep time with the date "1970-1-1"
 * to form a complete date-time string. The resulting date-time string is then converted to a UNIX timestamp
 * using the `ConvertSleepTimeToUnix` function.
 *
 * @return The sleep time represented as a UNIX timestamp.
 */
int GetSleepTime();
/**
 * @brief Retrieves the security token from the Hawkbit server response.
 *
 * This function retrieves the security token from the `hawkbit.http_output_buffer`, which should contain the
 * response received from the Hawkbit server. It parses the JSON response using cJSON library and looks for the
 * "securityToken" field. If the field is found, the security token is extracted and stored in the `hawkbit.security_token`
 * variable. The function returns true (1) if the security token is successfully retrieved, and false (0) otherwise.
 *
 * @return True (1) if the security token is successfully retrieved, false (0) otherwise.
 */
bool GetSecurityToken();
/**
 * @brief Log into the Hawkbit server and retrieves the server response.
 *
 * This function is responsible for logging into the Hawkbit server by constructing the appropriate URL
 * and authentication header. It uses the device's unique ID to form the URL for the target endpoint.
 * The authentication credentials are encoded using Base64 encoding. The constructed URL and authentication
 * header are then used to perform an HTTP GET request to the Hawkbit server, and the server response is
 * stored in the `hawkbit.http_output_buffer`.
 *
 * Note: The macro values CONFIG_HAWKBIT_SERVER_PATH, HAWKBIT_USER, HAWKBIT_PASSCODE, and the function
 * mac2string() are assumed to be defined elsewhere.
 */
void LogInHawkbit();

#endif  //HAWKBIT_JSON_H_