#include "rfid/rfid.h"
#include "esp_log.h"
#include "nvs_storage.h"
#include <stdio.h>
#include <string.h>

#include "cJSON.h"
#include "driver/uart.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

#include "driver/gpio.h"
#include "freertos/ringbuf.h"
#include "hal/uart_hal.h"
#include "sdkconfig.h"
#include "soc/soc.h"


#include "fram/fram.h"
#include "main.h"
#include "queues.h"
#include "semaphore_mutex.h"
#include "tcp/tcp_definitions.h"

#include "wi_fi/wi_fi.h"  // Ensure you have the correct path if needed

extern void start_softap_mode();  // Declare the function from wi_fi.c

static const char *TAG = "RFID";


// RX TOUT interrupt after this number of symbols on current baudrate (end of message condition)
#define SMARTKNIT_REV6
#ifdef SMARTKNIT_REV5
#define EM_18_UART_PORT_NUM (2)
#define TEST_RXD            (16)
#elif defined(SMARTKNIT_REV6)
#define EM_18_UART_PORT_NUM (1)
#define TEST_RXD            (18)
#endif
#define TEST_TOUT_SYMB     (1)
#define TEST_RETRIES       (15)
#define TEST_BUF_SIZE      (256)
#define TEST_TXD           (-1)
#define TEST_RTS           (-1)
#define TEST_CTS           (-1)
#define RXFIFO_FULL_THRD   (2)    // Set threshold for RX_FULL interrupt
#define TEST_RX_TIMEOUT_MS (200)  // RX response timeout after sent request
#define TEST_RX_TOUT_TICKS (pdMS_TO_TICKS(TEST_RX_TIMEOUT_MS))
#define FASHION_AND_TRENDS 1
#define KLASH              2
#define KAY_AND_EEMS       3
#define COMPANY            FASHION_AND_TRENDS
#define Delayed_scanning

#if COMPANY == FASHION_AND_TRENDS
const uint8_t programmerCard1[CARD_ID_SIZE] = {0, 3, 67, 82, 86};
const uint8_t programmerCard2[CARD_ID_SIZE] = {0, 3, 65, 30, 6};

const uint8_t screenAlterCard1[CARD_ID_SIZE] = {0, 3, 54, 35, 64};
const uint8_t screenAlterCard2[CARD_ID_SIZE] = {0, 3, 40, 46, 21};

const uint8_t credentialsCard1[CARD_ID_SIZE] = {0, 3, 63, 27, 75};
const uint8_t credentialsCard2[CARD_ID_SIZE] = {0, 3, 20, 34, 11};
const uint8_t credentialsCard3[CARD_ID_SIZE] = {00, 12, 40, 50, 85};
const uint8_t credentialsCard4[CARD_ID_SIZE] = {00, 12, 13, 14, 48};
const uint8_t credentialsCard5[CARD_ID_SIZE] = {00, 12, 15, 85, 04};
const uint8_t credentialsCard6[CARD_ID_SIZE] = {00, 12, 40, 93, 86};
const uint8_t credentialsCard7[CARD_ID_SIZE] = {00, 12, 16, 04, 67};
#elif COMPANY == KLASH
const uint8_t programmerCard1[CARD_ID_SIZE] = {0, 2, 93, 59, 1};
const uint8_t programmerCard2[CARD_ID_SIZE] = {0, 2, 95, 53, 66};

const uint8_t screenAlterCard1[CARD_ID_SIZE] = {0, 2, 88, 11, 83};
const uint8_t screenAlterCard2[CARD_ID_SIZE] = {0, 2, 93, 58, 92};

const uint8_t credentialsCard1[CARD_ID_SIZE] = {0, 2, 94, 26, 15};
const uint8_t credentialsCard2[CARD_ID_SIZE] = {0, 8, 92, 4, 95};
#elif COMPANY == KAY_AND_EEMS
const uint8_t programmerCard1[CARD_ID_SIZE] = {0, 5, 72, 49, 59};
const uint8_t programmerCard2[CARD_ID_SIZE] = {0, 5, 72, 74, 49};

const uint8_t screenAlterCard1[CARD_ID_SIZE] = {0, 3, 42, 71, 78};
const uint8_t screenAlterCard2[CARD_ID_SIZE] = {0, 5, 72, 80, 37};

const uint8_t credentialsCard1[CARD_ID_SIZE] = {0, 5, 72, 82, 81};
const uint8_t credentialsCard2[CARD_ID_SIZE] = {0, 5, 72, 83, 33};
// Define card data for KAY_AND_EEMS here if needed

#elif COMPANY == NEW
const uint8_t programmerCard1[CARD_ID_SIZE] = {0, 5, 72, 49, 59};
const uint8_t programmerCard2[CARD_ID_SIZE] = {0, 5, 72, 74, 49};

const uint8_t screenAlterCard1[CARD_ID_SIZE] = {0, 3, 42, 71, 78};
const uint8_t screenAlterCard2[CARD_ID_SIZE] = {0, 5, 72, 80, 37};

const uint8_t credentialsCard1[CARD_ID_SIZE] = {0, 5, 72, 82, 81};
const uint8_t credentialsCard2[CARD_ID_SIZE] = {0, 5, 72, 83, 33};
// Define card data for KAY_AND_EEMS here if needed
#endif

//*  POC universal cards
const uint8_t programmerCard_poc[CARD_ID_SIZE]  = {0, 3, 62, 3, 4};    // POC universal
const uint8_t credentialsCard_poc[CARD_ID_SIZE] = {0, 3, 20, 34, 11};  // POC universal
const uint8_t screenAlterCard_poc[CARD_ID_SIZE] = {0, 3, 10, 61, 68};  // POC universal

//* production universal cards
const uint8_t programmerCard_production[CARD_ID_SIZE]  = {0, 5, 51, 64, 95};    //production universal
const uint8_t screenAlterCard_production[CARD_ID_SIZE] = {0, 5, 74, 39, 92};    //production universal
const uint8_t credentialsCard_production[CARD_ID_SIZE] = {00, 01, 07, 77, 86};  //production universal
//* Developer  universal cards
const uint8_t programmerCard_developer[CARD_ID_SIZE]  = {0, 9, 2, 74, 47};     //developer universal
const uint8_t screenAlterCard_developer[CARD_ID_SIZE] = {0, 13, 28, 78, 75};   //developer universal
const uint8_t credentialsCard_developer[CARD_ID_SIZE] = {00, 12, 40, 18, 53};  //developer universal
static uart_hal_context_t hal;
static portMUX_TYPE spin_lock = portMUX_INITIALIZER_UNLOCKED;
uint16_t length               = 0;
uint8_t rxbuf[20]             = {0x00};

const int buzzNow = 1;

//* programmer variables
char rfid_tag[20];
uint8_t is_rfid_scanned = 0;
uint8_t is_api_hit      = 0;
/**
 * @brief Check if the RFID card scan or not 
 * 
 * @param param 
 */
static void card_task(void *param);
/**
 * @brief Get scanned card tag and send it to Queue
 * 
 * @param cardUID 
 */
static void sendCardUID(uint8_t *cardUID);
/**
 * @brief Initialize the UART interface
 * 
 */
static void uart_init(void);
static size_t hex10_to_bytes(const char *hexStr, uint8_t *outBuf, size_t outLen)
{
    if (!hexStr || !outBuf || outLen < 5)
        return 0;

    // Expect at least 10 hex chars (5 bytes)
    size_t i;
    for (i = 0; i < 5; ++i)
    {
        unsigned int val;
        if (sscanf(&hexStr[i * 2], "%2x", &val) != 1)
            return 0;
        outBuf[i] = (uint8_t)val;
    }
    return 5;
}
static void sendCardUID(uint8_t *cardUID)
{
    device_data.lcd_msg_flag = MSG_CURRENT_SCANNED_CARD;
    device_data.rgb_led_flag = JUST_SCAN_CARD;
    xTaskNotifyGive(xBuzzerTask);  // set buzzer on card scan

    // vTaskDelay(5000 / portTICK_PERIOD_MS);

    //** First check if Programmer Card is Scanned
    if ((memcmp(programmerCard1, cardUID, CARD_ID_SIZE) == 0) || (memcmp(programmerCard2, cardUID, CARD_ID_SIZE) == 0) || (memcmp(programmerCard_production, cardUID, CARD_ID_SIZE) == 0) ||
        (memcmp(programmerCard_poc, cardUID, CARD_ID_SIZE) == 0) || (memcmp(programmerCard_developer, cardUID, CARD_ID_SIZE) == 0))
    {
        write_programmer_status_to_nvs(!device_data.isProgrammerDev);
        xTaskNotifyGive(xBuzzerTask);  // set buzzer on card scan
        vTaskDelay(700 / portTICK_PERIOD_MS);
        esp_restart();
    }
    else if ((memcmp(credentialsCard1, cardUID, CARD_ID_SIZE) == 0) || (memcmp(credentialsCard2, cardUID, CARD_ID_SIZE) == 0) || (memcmp(credentialsCard3, cardUID, CARD_ID_SIZE) == 0) || (memcmp(credentialsCard4, cardUID, CARD_ID_SIZE) == 0) || (memcmp(credentialsCard_production, cardUID, CARD_ID_SIZE) == 0) ||
             (memcmp(credentialsCard_poc, cardUID, CARD_ID_SIZE) == 0) || (memcmp(credentialsCard_developer, cardUID, CARD_ID_SIZE) == 0) || (memcmp(credentialsCard5, cardUID, CARD_ID_SIZE) == 0) || (memcmp(credentialsCard6, cardUID, CARD_ID_SIZE) == 0) || (memcmp(credentialsCard7, cardUID, CARD_ID_SIZE) == 0) ||
             (memcmp(device_data.credentials.cr_card, cardUID, CARD_ID_SIZE) == 0))
    {
        if (device_data.is_soft_sp_server == false)
        {
            printf("Credentials setter: \n");
            device_data.rgb_led_flag = SUCCESSFUL_SCAN_FLAG;
            device_data.lcd_msg_flag = MSG_SUCCESS_CRED;
            xTaskNotifyGive(xBuzzerTask);
            esp_wifi_stop();
            vTaskDelay(pdMS_TO_TICKS(1000));  // Ensure WiFi stops before switching

            // Start SoftAP mode for provisioning
            start_softap_mode();
        }
        else
        {
            // device_data.rgb_led_flag = ERROR_SCAN_FLAG;
            // xTaskNotifyGive(xBuzzerTask);
            esp_restart();
        }
    }
    if (device_data.isProgrammerDev == true)  // TODO:
    {
        memcpy(device_data.card_data.currScannedCard,
               device_data.card_data.currLoginCard, CARD_ID_SIZE);
        xTaskNotifyGive(xBuzzerTask);  // set buzzer on card scan
    }
    else if ((memcmp(screenAlterCard1, cardUID, CARD_ID_SIZE) == 0) || (memcmp(screenAlterCard2, cardUID, CARD_ID_SIZE) == 0) || (memcmp(screenAlterCard_production, cardUID, CARD_ID_SIZE) == 0) ||
             (memcmp(screenAlterCard_poc, cardUID, CARD_ID_SIZE) == 0) || (memcmp(screenAlterCard_developer, cardUID, CARD_ID_SIZE) == 0))
    {
        xTaskNotifyGive(xBuzzerTask);
    }
    else if ((device_data.is_access_token_received) && (device_data.is_socket_connected))
    {
        xTaskNotifyGive(xLcdChangeTask);
        xTaskNotifyGive(xOperatorMonitorTask);
        xQueueSendToBack(Q_rfid, cardUID, 3000 / portTICK_RATE_MS);
    }
    else if ((device_data.login_status == LOGIN_STATUS) && (!device_data.is_socket_connected))
    {
        if (CheckCRC())
        {

            xTaskNotifyGive(xBuzzerTask);  // set buzzer on card scan
            SaveHistoryDataToFram(cardUID, &device_data.unix_time);
            device_data.lcd_msg_flag = MSG_SAVE_CARD_FRAM;
            device_data.rgb_led_flag = SAVED_IN_FRAM;
            vTaskDelay(5000 / portTICK_PERIOD_MS);
            ESP_LOGD(TAG, "DATA IS SAVED TO FRAM %d %lld", fram_config.pending_event, device_data.unix_time);
            // xQueueSendToBack(Q_rfid, cardUID, 3000 / portTICK_RATE_MS);
        }
        else
        {
            ESP_LOGE(TAG, "No FRAM is present");
        }
    }
    //** Just for the Programmer Mode
    if (is_api_hit)
    {
        sprintf(rfid_tag, CARDSTR, CARD2STR(cardUID));
        ESP_LOGI(TAG, "api hit");
        is_api_hit = 0;
    }
    is_rfid_scanned = 1;
}
bool rfidCheckCrc(char *hexString)
{
    uint8_t xorData = 0;
    // Loop through the input hex string and calculate the XOR of the first 5 bytes
    for (int i = 0; i < 10; i += 2)
    {
        char str[3];
        uint8_t val;
        strncpy(str, &hexString[i], 2);
        str[2] = '\0';

        // Convert hex characters to numeric values
        sscanf(str, "%hhx", &val);

        xorData ^= val;
    }

    // Check if the calculated XOR matches the last byte of the input
    char lastTwoChars[3];
    strncpy(lastTwoChars, &hexString[10], 2);
    lastTwoChars[2] = '\0';
    uint8_t lastTwoVal;
    sscanf(lastTwoChars, "%hhx", &lastTwoVal);

    return xorData == lastTwoVal;
}

// Function to extract and convert a specified part of the hex string to a decimal number
void calculate_card_uid(char *hexString, uint8_t tagid[5])
{
    // Extract the required part of the hex string (characters 3 to 10)
    char hexPart[9];
    strncpy(hexPart, &hexString[2], 8);
    hexPart[8] = '\0';

    // Convert the hexadecimal part to a decimal number
    uint64_t code = strtoull(hexPart, NULL, 16);

    // Convert the decimal number to a string with leading zeros
    char decimalString[11];
    sprintf(decimalString, "%010llu", code);

    // Copy the decimalString to the tagid array
    for (int i = 0; i < 5; i++)
    {
        tagid[i] = (decimalString[i * 2] - '0') * 10 + (decimalString[i * 2 + 1] - '0');
    }
}
static IRAM_ATTR void uart_intr_handle(void *arg)
{
    // uint16_t rx_fifo_len, status = 0;
    uint16_t rx_fifo_len       = 0;
    uint16_t i                 = 0;
    portBASE_TYPE HPTaskAwoken = pdTRUE;
    // status                     = UART1.int_st.val;   // read UART interrupt Status
    length = rx_fifo_len = UART1.status.rxfifo_cnt;  // read number of bytes in UART buffer

    portENTER_CRITICAL(&spin_lock);
    ESP_EARLY_LOGI("UART FULL INT", "UART Data Length %d bytes.", rx_fifo_len);
    while (rx_fifo_len)
    {
        rxbuf[i++] = UART1.fifo.rxfifo_rd_byte;  // read all bytes
        rx_fifo_len--;
    }
    uart_clear_intr_status(EM_18_UART_PORT_NUM, UART_RXFIFO_FULL_INT_CLR | UART_RXFIFO_TOUT_INT_CLR);
    if (HPTaskAwoken == pdTRUE)
    {
        portYIELD_FROM_ISR();
    }
    portEXIT_CRITICAL(&spin_lock);
}

static void uart_init(void)
{
    uart_config_t uart_conf;
    uart_conf.baud_rate  = 9600;
    uart_conf.data_bits  = UART_DATA_8_BITS;
    uart_conf.parity     = UART_PARITY_DISABLE;
    uart_conf.stop_bits  = UART_STOP_BITS_1;
    uart_conf.flow_ctrl  = UART_HW_FLOWCTRL_DISABLE;
    uart_conf.source_clk = UART_SCLK_APB;
    hal.dev              = UART_LL_GET_HW(EM_18_UART_PORT_NUM);  // initialize the driver HAL layer
    ESP_ERROR_CHECK(uart_param_config(EM_18_UART_PORT_NUM, &uart_conf));
    ESP_ERROR_CHECK(uart_set_pin(EM_18_UART_PORT_NUM, TEST_TXD, TEST_RXD, TEST_RTS, TEST_CTS));
    ESP_ERROR_CHECK(uart_driver_install(EM_18_UART_PORT_NUM, 1024, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_isr_free(EM_18_UART_PORT_NUM));
    // register new UART subroutine
    uart_intr_config_t uart_intr = {
        .intr_enable_mask   = UART_INTR_RXFIFO_TOUT | UART_INTR_RXFIFO_FULL,
        .rxfifo_full_thresh = 12,
        .rx_timeout_thresh  = 20000,
    };
    ESP_ERROR_CHECK(uart_intr_config(EM_18_UART_PORT_NUM, &uart_intr));
    ESP_ERROR_CHECK(uart_isr_register(EM_18_UART_PORT_NUM, uart_intr_handle, NULL, ESP_INTR_FLAG_IRAM, NULL));
    ESP_ERROR_CHECK(uart_enable_rx_intr(EM_18_UART_PORT_NUM));
}
static void card_with_delay_task(void *param)
{
    static bool isProcessing        = false;   // Flag to indicate processing state
    uint8_t card[5]                 = {0x00};  // Array to store card ID
    static uint32_t lastProcessTime = 0;       // Time of the last processed card
    while (1)
    {
        if (length != 0 && !isProcessing)  // Process a new card only if not in delay mode
        {
            length          = 0;                    // Reset the length flag
            isProcessing    = true;                 // Enter delay mode
            lastProcessTime = xTaskGetTickCount();  // Record current time
            if (strcmp((char *)rxbuf, "0000000000") == 0)
            {
                printf("Ignoring invalid card UID: %s\n", rxbuf);
            }
            else if (rfidCheckCrc((char *)rxbuf))
            {
                // Calculate the decimal value from the specified hex part
                calculate_card_uid((char *)rxbuf, card);

                printf("Tag ID: ");
                for (int i = 0; i < 5; i++)
                {
                    printf("%02d ", card[i]);
                }
                sendCardUID(card);
                printf("\n");
            }
            else
            {
                printf("Invalid card UID: %s\n", rxbuf);
            }
            memset(rxbuf, 0x00, sizeof(rxbuf));
            memset(card, 0x00, sizeof(card));
        }
        if (isProcessing)
        {
            length = 0;  // Reset the length flag
            memset(rxbuf, 0x00, sizeof(rxbuf));
            memset(card, 0x00, sizeof(card));
            // Check if 5 seconds have elapsed since the last card processing
            if ((xTaskGetTickCount() - lastProcessTime) >= (2000 / portTICK_PERIOD_MS))
            {
                isProcessing = false;  // Exit delay mode after 3 seconds
                printf("Scan CARD Delay Completed\n");
            }
        }
        vTaskDelay(10 / portTICK_PERIOD_MS);  // Task delay to prevent busy looping
    }
}
static void card_task(void *param)
{
    uint8_t card[5] = {0x00};
    while (1)
    {
        if (length != 0)
        {
            length = 0;
            if (strcmp((char *)rxbuf, "0000000000") == 0)
            {
                printf("Ignoring invalid card UID: %s\n", rxbuf);
            }
            else if (rfidCheckCrc((char *)rxbuf))
            {
                // Calculate the decimal value from the specified hex part
                calculate_card_uid((char *)rxbuf, card);

                // Print the contents of the tagid array
                printf("Tag ID: ");
                for (int i = 0; i < 5; i++)
                {
                    printf("%02d ", card[i]);
                }
                sendCardUID(card);
                printf("\n");
            }
            else
            {
                printf("Invalid card UID: %s\n", rxbuf);
            }
            memset(rxbuf, 0x00, sizeof(rxbuf));
            memset(card, 0x00, sizeof(card));
        }
        else
        {
        }
        vTaskDelay(10 / portTICK_PERIOD_MS);
    }
}

void rfid_init()
{
    uart_init();
#if defined Delayed_scanning
    xTaskCreatePinnedToCore(&card_with_delay_task, "card_with_delay_task", 1024 * 3, NULL, 7, NULL, 0);
    xTaskNotifyGive(xBuzzerTask);  // set buzzer on
#else
    xTaskCreate(&card_task, "card_task", 1024 * 3, NULL, 8, NULL);
    xTaskNotifyGive(xBuzzerTask);  // set buzzer on
#endif
}
