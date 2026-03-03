// STD Library
#include "stdbool.h"
#include "stdio.h"
#include "stdlib.h"
#include "string.h"
#include "time.h"
// IDF Lib
#include "base64.h"
#include "cJSON.h"
#include "esp_log.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
//Local Lib
#include "Hawkbit.h"
#include "HawkbitHtpp.h"
#include "mesh/node_dev_write_bts.h"

static const char *TAG = "HAWKBIT_JSON";

char hawkbit_sleep_str[32];
int GetSleepTime();
int CheckDeploymentAvailable();

int HawkbitPolling()
{
    int i;

    HttpGet(hawkbit.hawkbit_url, hawkbit.http_output_buffer, HTTP_INPUT_BUFFER_SIZE, hawkbit.hawkbit_authentication);
    i = CheckDeploymentAvailable();

    return i;
}
/**
 * @brief This function is use to check either deployment is available or not.
 *
 * @return true
 * @return false
 */

int CheckDeploymentAvailable()
{

    char *ptr;
    int flag      = 0;
    cJSON *root   = cJSON_Parse(hawkbit.http_output_buffer);
    cJSON *config = cJSON_GetObjectItem(root, "config");
    if (config == NULL)
    {
        flag = 2;
        cJSON_Delete(root);
        return flag;
    }
    cJSON *polling = cJSON_GetObjectItem(config, "polling");
    ptr            = cJSON_GetObjectItem(polling, "sleep")->valuestring;
    strcpy(hawkbit_sleep_str, ptr);

    cJSON *_links          = cJSON_GetObjectItem(root, "_links");
    cJSON *deployment_base = cJSON_GetObjectItem(_links, "deploymentBase");

    if (deployment_base != NULL)
    {
        ESP_LOGI(TAG, "HAWKBIT DEPLOYMENT IS AVAILABELE GOING FOR NEXT CHECK");
        flag = 1;
    }
    else
    {
        ESP_LOGI(TAG, "HAWKBIT DEPLOYMENT IS NOT AVAILABLE");
        flag = 0;
    }

    cJSON_Delete(root);

    return flag;
}
/**
 * @brief this Functioin is use to bring artifact link.
 *
 */
void GetBaseDeployment()
{
    char *href;

    cJSON *root            = cJSON_Parse(hawkbit.http_output_buffer);
    cJSON *_links          = cJSON_GetObjectItem(root, "_links");
    cJSON *deployment_base = cJSON_GetObjectItem(_links, "deploymentBase");
    href                   = cJSON_GetObjectItem(deployment_base, "href")->valuestring;
    HttpGet(href, hawkbit.http_output_buffer, HTTP_OUTPUT_BUFFER_SIZE, hawkbit.hawkbit_authentication);

    cJSON_Delete(root);
}
/**
 * @brief This function is used to get base Deployment.
 *
 */
void GetDeploymentLink()
{
    char *ptr;

    cJSON *root   = cJSON_Parse(hawkbit.http_output_buffer);
    char *feed_id = cJSON_GetObjectItem(root, "id")->valuestring;
    strcpy(hawkbit.deployment_id, feed_id);
    cJSON *deployment        = cJSON_GetObjectItem(root, "deployment");
    cJSON *Chunk_array       = cJSON_GetObjectItem(deployment, "chunks");
    cJSON *Chunk             = cJSON_GetArrayItem(Chunk_array, 0);
    cJSON *Artifacts_array   = cJSON_GetObjectItem(Chunk, "artifacts");
    cJSON *Artifacts         = cJSON_GetArrayItem(Artifacts_array, 0);
    cJSON *lin_obj           = cJSON_GetObjectItem(Artifacts, "_links");
    cJSON *download_http_obj = cJSON_GetObjectItem(lin_obj, "download-http");
    ptr                      = cJSON_GetObjectItem(download_http_obj, "href")->valuestring;
    strcpy(hawkbit.artifact_link, ptr);
    ESP_LOGI(TAG, "ARTIFACT_LINK:%s", hawkbit.artifact_link);

    cJSON_Delete(root);
}

bool GetSecurityToken()
{
    if (strlen(hawkbit.http_output_buffer) > 0 && hawkbit.http_output_buffer != NULL)
    {
        cJSON *root = cJSON_Parse(hawkbit.http_output_buffer);
        if (root == NULL)
        {
            cJSON_Delete(root);
            return false;  // JSON parsing failed
        }
        cJSON *token_item = cJSON_GetObjectItem(root, "securityToken");
        if (token_item == NULL || !cJSON_IsString(token_item))
        {
            cJSON_Delete(root);
            return false;  // "securityToken" key not found or value is not a string
        }

        const char *ptr = token_item->valuestring;
        if (strlen(ptr) >= sizeof(hawkbit.security_token))
        {
            cJSON_Delete(root);
            return false;  // Security token exceeds the buffer size
        }

        strcpy(hawkbit.security_token, ptr);
        cJSON_Delete(root);
        return true;  // Successfully retrieved and copied security token
    }
    return false;  // Invalid input buffer or buffer size is zero
}
void LogInHawkbit()
{
    char temp[100];
    char *ptr;
    sprintf(hawkbit.hawkbit_url, "%s%s%s%s%s",
            "http://", CONFIG_HAWKBIT_SERVER_PATH,
            "/rest/v1/", "targets/",
            mac2string(device_data.deviceUId));

    sprintf(temp, "%s%s%s", HAWKBIT_USER, ":", HAWKBIT_PASSCODE);
    ptr = base64_encode(temp, strlen(temp), NULL);
    ESP_LOGI(TAG, "BASE64 ENCODE %s:", ptr);
    sprintf(hawkbit.hawkbit_authentication, "%s%s", "Basic ", ptr);
    ESP_LOGI(TAG, "%s:", hawkbit.hawkbit_authentication);

    HttpGet(hawkbit.hawkbit_url, hawkbit.http_output_buffer, HTTP_OUTPUT_BUFFER_SIZE, hawkbit.hawkbit_authentication);
}
/**
 * @brief This function is used to get feed back object for Hawkbit.
 *
 */
void FeedBackObj()
{
    memset(hawkbit.http_input_buffer, 0, HTTP_INPUT_BUFFER_SIZE);

    const char *feedback_msg[] = {"feedback message"};
    cJSON *feed_back;
    cJSON *status;
    cJSON *progress;
    cJSON *result;
    char *ptr;
    feed_back = cJSON_CreateObject();

    cJSON *stringArray = cJSON_CreateStringArray(feedback_msg, 1);
    cJSON_AddStringToObject(feed_back, "id", hawkbit.deployment_id);
    cJSON_AddItemToObject(feed_back, "status", status = cJSON_CreateObject());
    cJSON_AddItemToObject(status, "result", result = cJSON_CreateObject());
    cJSON_AddItemToObject(result, "progress", progress = cJSON_CreateObject());
    cJSON_AddNumberToObject(progress, "of", 1);
    cJSON_AddNumberToObject(progress, "cnt", 1);
    cJSON_AddStringToObject(result, "finished", "success");
    cJSON_AddStringToObject(status, "execution", "closed");
    cJSON_AddItemToObject(status, "details", stringArray);
    ptr = cJSON_Print(feed_back);
    strcat(hawkbit.http_input_buffer, ptr);
    free(ptr);
    ESP_LOGI(TAG, "CREATED JSON PACKECTE:%s", hawkbit.http_input_buffer);

    cJSON_Delete(feed_back);
}
/**
 * @brief This function is used to get feedbackurl.
 *
 */
void FeedBackUrl()
{
    memset(hawkbit.hawkbit_feed_Back_url, 0, HAWKBIT_FEED_BACK_URL_SIZE);
    sprintf(hawkbit.hawkbit_feed_Back_url, "%s%s%s%s%s%s%s%s%s%s",
            "http://", CONFIG_HAWKBIT_SERVER_PATH,
            "/", CONFIG_HAWKBIT_TENANTS, "/controller/v1/",
            mac2string(device_data.deviceUId), "/deploymentBase/",
            hawkbit.deployment_id, "/", "feedback");
    ESP_LOGI(TAG, "FEED_BACK_LINK:%s", hawkbit.hawkbit_feed_Back_url);
}

void SendFeedBack()
{
    FeedBackObj();
    FeedBackUrl();
    while (1)
    {

        if (!HttpPost(hawkbit.hawkbit_feed_Back_url, hawkbit.http_input_buffer, HTTP_INPUT_BUFFER_SIZE, hawkbit.hawkbit_authentication))
        {
            ESP_LOGI(TAG, "FEED BACK IS NOT SEND TO HAWKBIT AGAIN TRYING");
            vTaskDelay(1000 / portTICK_PERIOD_MS);
        }
        else
        {
            ESP_LOGI(TAG, "FEED TO HAWKBIT IS SUCESSFULLY SEND");
            break;
        }
    }
}
int ConvertSleepTimeToUnix(char *sleep)
{
    struct tm result;
    // time_t t;
    time_t epoch;
    /* Convert the string to a struct tm. */
    memset(&result, 0, sizeof(struct tm));
    strptime(sleep, "%Y-%m-%d %T", &result);
    epoch = mktime(&result);
    return (int)1000 * epoch;
}

int GetSleepTime()
{
    char ptr[50];

    sprintf(ptr, "%s%s%s", "1970-1-1", " ",
            (char *)hawkbit_sleep_str);
    ESP_LOGI(TAG, "UNIX STRING%s", ptr);
    return ConvertSleepTimeToUnix(ptr);
}
