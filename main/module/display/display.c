//STD lib
#include "stdint.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
// IDF LIB
#include "driver/gpio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
// Application LIB
#include "firmware_version/firmware_version.h"
#include "energy_meter/hlw8032_bts.h"
#include "fontBasic.h"
#include "main.h"
#include "mesh/node_dev_write_bts.h"
#include "semaphore_mutex.h"
#include "Ssd1306CommandHandler.h"
#include "Ssd1306ProtocolHandler.h"
#include "tcp/tcp_client_write.h"
#include "tcp/tcp_definitions.h"
#include "display/display.h"
#include "esp_wifi.h"
#include "fram/fram.h"

static bool device_was_in_prog      = false;
static bool screenChangeCardScanned = false;
static bool tdisplay                = false;
SSD1306_t dev;

#define PI 3.14159265
esp_err_t rtc_display_time(void);

/**
 * @brief Clear Screen
 * 
 * @param dev device handle
 */
static void clear_screen();

/**
 * @brief Clear Line
 * 
 * @param dev 
 * @param lineNum 
 */
static void clear_line(int lineNum);

/**
 * @brief Display Programmer Mode Data
 * 
 * @param prev_Display 
 * @param dev 
 */
static void programmer_display(display_t *prev_Display);

/**
 * @brief Display Operation Mode Data
 * 
 * @param prev_Display 
 * @param dev 
 */
static void operation_display(display_t *prev_Display);
/**
 * @brief Shows operation and programmer mode statuses and update them in real time
 * 
 * @param arg 
 */
static void oled_task();
/**
 * @brief Screen changing task
 * 
 */
static void screen_change_task();
/**
 * @brief Initialization of OLED display
 * 
 */
static void ssid_1306_init(void);
// Global debug variable

esp_err_t txt_display(const char *txt)
{


    get_I2c_lock(NULL);

    const char *text_num = NULL;
    text_num             = txt;
    int totalLen         = strlen(text_num);
    int totalChunks      = (totalLen + MAX_LINE_CHARS - 1) / MAX_LINE_CHARS;
    char lineBuf[MAX_LINE_CHARS + 1];

    // Split text into 11-char chunks
    char lines[totalChunks][MAX_LINE_CHARS + 1];
    for (int i = 0; i < totalChunks; i++)
    {
        memset(lineBuf, 0, sizeof(lineBuf));
        strncpy(lineBuf, text_num + (i * MAX_LINE_CHARS), MAX_LINE_CHARS);
        strcpy(lines[i], lineBuf);
    }

    int visibleLines = startPage - endPage + 1;     // e.g., 7-3 = 5 lines
    int totalScrolls = totalChunks + visibleLines;  // scroll until all lines exit the top

    for (int pos = 0; pos < totalScrolls; pos++)
    {

        // clear visible pages
        for (int p = startPage; p >= endPage; p--)
        {
            Ssd1306CommandHandlerDisplayTextatPosition(&dev, p, 0, "                     ", 22, false);
        }

        // draw from bottom (startPage) upward
        for (int line = 0; line < visibleLines; line++)
        {
            int chunkIndex = pos - line;
            if (chunkIndex >= 0 && chunkIndex < totalChunks)
            {
                int page = startPage - line;  // draw line 0 at page7, line1 at page6, etc.
                Ssd1306CommandHandlerDisplayTextatPosition(&dev, page, 10, lines[chunkIndex], strlen(lines[chunkIndex]), false);
            }
        }

        vTaskDelay(500 / portTICK_RATE_MS);
    }


    return_I2c_lock(NULL);  //* Unlocked

    return ESP_OK;
}
void drawThickCircularProgress(SSD1306_t *dev, int xc, int yc, int radius, int thickness, int progress)
{
    int angle_start = 0;
    int angle_end   = (progress * 360) / 100;  // Convert percentage to degrees

    for (int r = radius; r < radius + thickness; r++)
    {  // Loop for thickness
        for (int angle = angle_start; angle <= angle_end; angle += 2)
        {                                    // Increment by 2° for smooth arc
            float rad = angle * PI / 180.0;  // Convert degrees to radians
            int x     = xc + (r * cos(rad));
            int y     = yc + (r * sin(rad));

            _Ssd1306CommandHandler_pixel(dev, x, y, false);  // Draw thick arc
        }
    }

    Ssd1306CommandHandlerShowBuffer(dev);  // Update display
}

static void clear_screen()
{
    Ssd1306CommandHandlerClearScreen(&dev, false);
    Ssd1306CommandHandlerContrast(&dev, 0xff);
}
static void clear_data()
{
    for (uint8_t i = 2; i < 7; i++)
    {
        Ssd1306CommandHandlerClearLine(&dev, i, false);
    }
}

static void clear_line(int lineNum)
{
    Ssd1306CommandHandlerClearLine(&dev, lineNum, false);
}

static void programmer_display(display_t *prev_Display)
{
    // Ssd1306CommandHandlerDisplayText(&dev, 3, display.devIP, strlen(display.devIP), false);
    // memcpy(prev_Display->devIP, display.devIP, strlen(display.devIP));
    // char start[30];
    // char start2[30];
    // memmove(start, SPACES, 4);
    // memmove(start + 4, display.devMAC, 8);
    // memmove(start2, SPACES, 4);
    // memmove(start2 + 4, &display.devMAC[9], 8);
    // memmove(start2 + 12, "    ", 4);
    // Ssd1306CommandHandlerDisplayText(&dev, 5, start, 12, false);
    // Ssd1306CommandHandlerDisplayText(&dev, 7, start2, 16, false);
}


void display_data_for_udata(char *prevDisplay, char *currentDisplay, uint8_t lineNo)
{
    if (memcmp(prevDisplay, currentDisplay, strlen(prevDisplay)))
    {
        clear_line(lineNo);
    }
    Ssd1306CommandHandlerDisplayText(&dev, lineNo, currentDisplay, strlen(currentDisplay), false);
    Ssd1306CommandHandlerDisplayTextScaled(&dev, lineNo, LOADINGSCREENHEADER1, strlen(LOADINGSCREENHEADER1), false, 2);
    memcpy(prevDisplay, currentDisplay, strlen(prevDisplay));
}

void display_data_for_udata1(char *prevDisplay, char *currentDisplay, uint8_t lineNo)
{
    if (memcmp(prevDisplay, currentDisplay, strlen(prevDisplay)))
    {
        clear_line(lineNo);
    }
    //Ssd1306CommandHandlerDisplayText(&dev, lineNo, currentDisplay, strlen(currentDisplay), false);
    //Ssd1306CommandHandlerDisplayTextScaled(&dev, lineNo, currentDisplay, strlen(currentDisplay), false, 2);
    Ssd1306CommandHandlerDisplayTextScaled(&dev, lineNo, currentDisplay, strlen(currentDisplay), false, 2);

    memcpy(prevDisplay, currentDisplay, strlen(prevDisplay));
}

void display_data_for_footer(char *currentDisplay, uint8_t lineNo)
{
    /* if (memcmp(prevDisplay, currentDisplay, strlen(prevDisplay)))
    {
        clear_line(lineNo);
    } */
    Ssd1306CommandHandlerDisplayText(&dev, lineNo, currentDisplay, strlen(currentDisplay), false);

    //memcpy(prevDisplay, currentDisplay, strlen(prevDisplay));
}
void display_data(char *prevDisplay, char *currentDisplay, uint8_t lineNo)
{
    if (memcmp(prevDisplay, currentDisplay, strlen(prevDisplay)))
    {
        clear_line(lineNo);
    }
    Ssd1306CommandHandlerDisplayText(&dev, lineNo, currentDisplay, strlen(currentDisplay), false);
    memcpy(prevDisplay, currentDisplay, strlen(prevDisplay));
}

void display_user_data(display_t *prev_Display)
{

    //* Display User ID
    if (device_data.login_status == 1)
    {
        // clear_screen();
        display_data_for_udata1(prev_Display->user, display.user, 0);
        //* Display bundle_n_pieces
        clear_line(2);
        clear_line(3);
        clear_line(4);
        clear_line(5);

        display_data_for_udata1(prev_Display->bundle_n_pieces, display.bundle_n_pieces, 3);
        //* Display Pieces Made
        //display_data(prev_Display->pieces, display.pieces, 4);
        //* Display Bundle Size
        //display_data(prev_Display->bundle_size, display.bundle_size, 6);
        //* Display footer of bundle_n_pieces
        display_data_for_footer(display.bnp_footer, 5);
    }
    else
    {

        Ssd1306CommandHandlerDisplayText(&dev, 2, " -- NO USER --  ", 19, false);
        Ssd1306CommandHandlerDisplayText(&dev, 3, "               ", 16, false);
        Ssd1306CommandHandlerDisplayText(&dev, 4, " PLEASE LOG IN  ", 19, false);
        //Ssd1306CommandHandlerDrawBox(&dev, 2, 12, 128, 52, false);
    }
}
void display_order_data(display_t *prev_Display)
{
    display_data_for_udata1(prev_Display->user, display.user, 0);
    //* Display Machine ID
    display_data(prev_Display->mach, display.mach, 3);
    //* Display Operation ID
    display_data(prev_Display->oper, display.oper, 4);
    //* Display Order ID
    display_data(prev_Display->order, display.order, 5);
}
void display_Stored_card_data(display_t *prev_Display)
{
    display_data_for_udata1(prev_Display->user, display.user, 0);
    Ssd1306CommandHandlerDisplayText(&dev, 3, DATA_STORED_T, 19, false);
    //* Display Total Stored Card
    display_data(prev_Display->storeTotalCards, display.storeTotalCards, 5);
}
void display_energy_data(display_t *prev_Display)
{
    //* Display Average Power
    display_data(prev_Display->power, display.power, 2);
    //* Display Current
    display_data(prev_Display->current, display.current, 4);
    //* Display Voltages
    display_data(prev_Display->voltage, display.voltage, 6);
}
void display_needle_time_data(display_t *prev_Display)
{
    //* Display Active Needle Time
    Ssd1306CommandHandlerDisplayText(&dev, 2, ACTIVE_NEEDLE_TIME_T, 17, false);
    Ssd1306CommandHandlerDisplayText(&dev, 4, HOUR_MINUTES_SECONDS_T, 17, false);
    display_data(prev_Display->activeNeedle, display.activeNeedle, 6);
    // //* Display Power Factor
    // display_data(prev_Display->power_factor, display.power_factor, 4);
    // //* Display Energy
    // display_data(prev_Display->energy, display.energy, 6);
}
void display_fw_version_data(display_t *prev_Display)
{
    // Ssd1306CommandHandlerDisplayText(&dev, 2, PROGRAMMER_SCREEN_FW_VERSION, 12, false);
    display_data(prev_Display->firmwareVersion, display.firmwareVersion, 4);
}


void display_trip_screen()
{
    while (1)
    {
        clear_data();
        vTaskDelay(500 / portTICK_RATE_MS);
        Ssd1306CommandHandlerDisplayText(&dev, 2, " Trip Occurred!!", 17, false);
        Ssd1306CommandHandlerDisplayText(&dev, 4, " Due to", 9, false);
        Ssd1306CommandHandlerDisplayText(&dev, 6, " Over current", 14, false);
        vTaskDelay(2000 / portTICK_RATE_MS);
    }
}

static void operation_display(display_t *prev_Display)
{
    if (device_data.is_soft_sp_server == true)
    {
        Ssd1306CommandHandlerDisplayText(&dev, 2, "--Config. Mode--", 16, false);
        Ssd1306CommandHandlerDisplayText(&dev, 4, " Update Device  ", 16, false);
        Ssd1306CommandHandlerDisplayText(&dev, 6, " Configuration  ", 16, false);
    }
    else
    {
        switch (device_data.operation_mode_screen)
        {
            case USER_SCREEN:

                display_user_data(prev_Display);

                break;
            case ORDER_SCREEN:

                display_order_data(prev_Display);

                break;
            case STOREDCARD_SCREEN:
                display_Stored_card_data(prev_Display);

            default:
                break;
        }
    }
}
void display_loading_screen()
{
    clear_screen();
    Ssd1306CommandHandlerDisplayTextScaled(&dev, 0, LOADINGSCREENHEADER1, strlen(LOADINGSCREENHEADER1), false, 2);

    for (int progress = 0; progress <= 100; progress += 10)
    {
        drawThickCircularProgress(&dev, 64, 45, 1, 15, progress);  // Center (64,32), Radius=20, Thickness=3
        vTaskDelay(pdMS_TO_TICKS(10));                             // Adjust delay for animation speed
        Ssd1306CommandHandlerShowBuffer(&dev);
    }
    // Ssd1306CommandHandlerClearLine(&dev, 6, 0);
    // Ssd1306CommandHandlerClearLine(&dev, 7, 0);
    clear_screen();

    //vTaskDelay(pdMS_TO_TICKS(1000));  // Adjust delay for animation speed
    Ssd1306CommandHandlerDisplayText(&dev, 1, LOADINGSCREENHEADER, strlen(LOADINGSCREENHEADER), false);
    Ssd1306CommandHandlerDisplayText(&dev, 3, PROGRAMMER_SCREEN_FW_VERSION1, strlen(PROGRAMMER_SCREEN_FW_VERSION1), false);
    // Ssd1306CommandHandlerDisplayText(&dev, 5, PROGRAMMER_SCREEN_FW_VERSION2,strlen(PROGRAMMER_SCREEN_FW_VERSION2), false);
    Ssd1306CommandHandlerDisplayText(&dev, 5, FIRMWARE_VERSION, strlen(FIRMWARE_VERSION), false);


    //Ssd1306CommandHandlerDrawBox(&dev, 2, 2, 128, 62, false);
    vTaskDelay(pdMS_TO_TICKS(1000));  // Adjust delay for animation speed
    clear_screen();
}
void display_wifi_signal(int rssi)
{
    unsigned char wifiSignalStrong[] = {0x00, 0x00, 0x0F, 0xF0, 0x10, 0x08,
                                        0x07, 0xE0, 0x08, 0x10, 0x03, 0xC0,
                                        0x00, 0x00, 0x01, 0x80};  // Full signal
    unsigned char wifiSignalMedium[] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                        0x07, 0xE0, 0x08, 0x10, 0x03, 0xC0,
                                        0x00, 0x00, 0x01, 0x80};  // Medium signal
    unsigned char wifiSignalWeak[]   = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                        0x00, 0x00, 0x00, 0x00, 0x03, 0xC0,
                                        0x00, 0x00, 0x01, 0x80};  // Weak signal

    unsigned char *selectedSignal;

    if (rssi >= -70)
    {
        selectedSignal = wifiSignalStrong;
        Ssd1306CommandHandlerBitmaps(&dev, OLED_WIFI_LOGO_XPOS, OLED_WIFI_LOGO_YPOS,
                                     selectedSignal, 16, 8, false);
    }
    else if (rssi >= -90)
    {
        selectedSignal = wifiSignalMedium;
        Ssd1306CommandHandlerBitmaps(&dev, OLED_WIFI_LOGO_XPOS, OLED_WIFI_LOGO_YPOS,
                                     selectedSignal, 16, 8, false);
    }
    else if (rssi >= -100)
    {
        selectedSignal = wifiSignalWeak;
        Ssd1306CommandHandlerBitmaps(&dev, OLED_WIFI_LOGO_XPOS, OLED_WIFI_LOGO_YPOS,
                                     selectedSignal, 16, 8, false);
    }
}
void display_epteck_name()
{
    // Ssd1306CommandHandlerDisplayText(&dev, 0, 0, epteckName, 32, 8, false);
    Ssd1306CommandHandlerDisplayText(&dev, 0, LOADINGSCREENHEADER, strlen(LOADINGSCREENHEADER), false);
}
void display_wifi_connected()
{
    wifi_ap_record_t wifi_info;
    if (esp_wifi_sta_get_ap_info(&wifi_info) == ESP_OK)
    {
        display_wifi_signal(wifi_info.rssi);
    }
    else
    {
        //  display_wifi_signal(-101);  // Consider it as disconnected
    }
}
void display_wifi_not_connected()
{
    unsigned char wifiNotConnected[] = {0x00, 0x30, 0x0f, 0xf0, 0x10, 0xc8,
                                        0x07, 0xe0, 0x09, 0x10, 0x03, 0xc0,
                                        0x04, 0x00, 0x05, 0x80};
    Ssd1306CommandHandlerBitmaps(&dev, OLED_WIFI_LOGO_XPOS, OLED_WIFI_LOGO_YPOS,
                                 wifiNotConnected, 16, 8, false);
}
void display_internet_ok()
{
    unsigned char internetOk[] = {0x00, 0x00, 0x14, 0x34, 0x77, 0x16, 0x14, 0x00};
    Ssd1306CommandHandlerBitmaps(&dev, OLED_INTERNET_LOGO_XPOS, OLED_INTERNET_LOGO_YPOS,
                                 internetOk, 8, 8, false);
}
void display_internet_down(uint8_t xPosition, uint8_t yPosition)
{
    //unsigned char intenetDown[] = {0x00, 0x42, 0x14, 0x3c, 0x7f, 0x1E, 0x55, 0x00};
    unsigned char intenetDown[] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    Ssd1306CommandHandlerBitmaps(&dev, xPosition, yPosition, intenetDown, 8, 8, false);
}
void display_blank_box8x8(uint8_t xPosition, uint8_t yPosition)
{

    unsigned char blankBox[] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

    Ssd1306CommandHandlerBitmaps(&dev, xPosition, yPosition, blankBox, 8, 8, false);
    unsigned char blankBox1[] = {0x3C,  // 00111100
                                 0x42,  // 01000010
                                 0x99,  // 10011001
                                 0x24,  // 00100100
                                 0x24,  // 00100100
                                 0x99,  // 10011001
                                 0x42,  // 01000010
                                 0x3C};

    Ssd1306CommandHandlerBitmaps(&dev, xPosition, yPosition, blankBox1, 8, 8, false);
    vTaskDelay(500 / portTICK_RATE_MS);
    Ssd1306CommandHandlerBitmaps(&dev, xPosition, yPosition, blankBox, 8, 8, false);
}
void display_messages()
{
    switch (device_data.lcd_msg_flag)
    {
        case MSG_INVALID_CARD:
            clear_screen();
            Ssd1306CommandHandlerDisplayText(&dev, 3, INVALID_T, strlen(INVALID_T), false);
            Ssd1306CommandHandlerDisplayText(&dev, 5, CARD_SCANNED_T, strlen(CARD_SCANNED_T), false);
            //Ssd1306CommandHandlerDrawBox(&dev, 0, 17, 128, 52, false);
            vTaskDelay(1000 / portTICK_RATE_MS);
            clear_screen();

            device_data.operation_mode_screen = 1;
            break;
        case MSG_SUCCESS:
            clear_screen();
            Ssd1306CommandHandlerDisplayText(&dev, 5, SUCCESSFULL_TU, strlen(SUCCESSFULL_TU), false);
            Ssd1306CommandHandlerDisplayText(&dev, 3, DEVICE_UPDATED_T, strlen(DEVICE_UPDATED_T), false);
            // Ssd1306CommandHandlerDrawBox(&dev, 2, 18, 128, 33, false);
            vTaskDelay(1000 / portTICK_RATE_MS);
            clear_screen();
            device_data.operation_mode_screen = 1;
            break;
        case UNREGISTERED_DEVICE:
            clear_screen();
            Ssd1306CommandHandlerDisplayText(&dev, 3, UNREGISTER_T, strlen(UNREGISTER_T), false);
            Ssd1306CommandHandlerDisplayText(&dev, 5, DEVICE_T, strlen(DEVICE_T), false);
            //Ssd1306CommandHandlerDrawBox(&dev, 2, 10, 128, 52, false);
            vTaskDelay(1000 / portTICK_RATE_MS);
            clear_screen();
            device_data.operation_mode_screen = 1;
            break;
        case DEVICE_NOT_ATTACHED:
            clear_screen();
            Ssd1306CommandHandlerDisplayText(&dev, 4, NOT_ASSIGNED_T, strlen(NOT_ASSIGNED_T), false);
            //Ssd1306CommandHandlerDrawBox(&dev, 2, 10, 128, 52, false);
            // blinker
            rgb_set_color(NONE, STATUS_INDICATION);
            vTaskDelay(pdMS_TO_TICKS(500));
            rgb_set_color(STATUS_LED_FAILURE, STATUS_INDICATION);
            vTaskDelay(pdMS_TO_TICKS(1000));
            // blinker end
            clear_screen();
            device_data.operation_mode_screen = 1;
            break;
        case INVALID_LOGIN:
            clear_screen();
            Ssd1306CommandHandlerDisplayText(&dev, 4, INVALID_LOGIN_T, strlen(INVALID_LOGIN_T), false);
            //Ssd1306CommandHandlerDrawBox(&dev, 2, 10, 128, 52, false);
            vTaskDelay(1000 / portTICK_RATE_MS);
            clear_screen();
            device_data.operation_mode_screen = 1;
            break;
        case BUNDLE_NOT_ACTIVATED:
            clear_screen();
            Ssd1306CommandHandlerDisplayText(&dev, 4, BUNDLE_INAVTIVE_T, strlen(BUNDLE_INAVTIVE_T), false);
            //Ssd1306CommandHandlerDrawBox(&dev, 2, 10, 128, 52, false);
            vTaskDelay(1000 / portTICK_RATE_MS);
            clear_screen();
            device_data.operation_mode_screen = 1;
            break;
        case BUNDLE_CARD_NOT_FOUND:
            clear_screen();
            Ssd1306CommandHandlerDisplayText(&dev, 4, INVALID_CARD_T, strlen(INVALID_CARD_T), false);
            //Ssd1306CommandHandlerDrawBox(&dev, 2, 10, 128, 52, false);
            vTaskDelay(1000 / portTICK_RATE_MS);
            clear_screen();
            device_data.operation_mode_screen = 1;
            break;
        case CARD_NOT_ALLOWED:
            clear_screen();
            Ssd1306CommandHandlerDisplayText(&dev, 4, NOT_ALLOWED_T, strlen(NOT_ALLOWED_T), false);
            //Ssd1306CommandHandlerDrawBox(&dev, 2, 10, 128, 52, false);
            vTaskDelay(1000 / portTICK_RATE_MS);
            clear_screen();
            device_data.operation_mode_screen = 1;
            break;
        case USER_VALIDITY_EXPIRED:
            clear_screen();
            Ssd1306CommandHandlerDisplayText(&dev, 3, SESSION_EXPIRES_T, strlen(SESSION_EXPIRES_T), false);
            //Ssd1306CommandHandlerDrawBox(&dev, 2, 10, 128, 52, false);
            vTaskDelay(1000 / portTICK_RATE_MS);
            clear_screen();
            device_data.operation_mode_screen = 1;
            break;
        case ALREADY_COMPLETED:
            clear_screen();
            Ssd1306CommandHandlerDisplayText(&dev, 4, COMPLETED_T, strlen(COMPLETED_T), false);
            //Ssd1306CommandHandlerDrawBox(&dev, 2, 10, 128, 52, false);
            vTaskDelay(1000 / portTICK_RATE_MS);
            clear_screen();
            device_data.operation_mode_screen = 1;
            break;
        case PREVIOUS_OPERATION_REQUIRED:
            clear_screen();
            Ssd1306CommandHandlerDisplayText(&dev, 3, PREVIOUS_T, strlen(PREVIOUS_T), false);
            Ssd1306CommandHandlerDisplayText(&dev, 5, OPERATION_T, strlen(OPERATION_T), false);
            Ssd1306CommandHandlerDisplayText(&dev, 7, REQUIRED_T, strlen(REQUIRED_T), false);
            //Ssd1306CommandHandlerDrawBox(&dev, 2, 2, 128, 62, false);
            vTaskDelay(1000 / portTICK_RATE_MS);
            clear_screen();
            device_data.operation_mode_screen = 1;
            break;
        case USER_ALREADY_LOGIN:
            clear_screen();
            Ssd1306CommandHandlerDisplayText(&dev, 4, ALREADY_LOGIN_T, strlen(ALREADY_LOGIN_T), false);
            //Ssd1306CommandHandlerDrawBox(&dev, 2, 10, 128, 52, false);
            vTaskDelay(1000 / portTICK_RATE_MS);
            clear_screen();
            device_data.operation_mode_screen = 1;
            break;
        case LOGIN_FIRST:
            clear_screen();
            Ssd1306CommandHandlerDisplayText(&dev, 4, LOGIN_FIRST_T, strlen(LOGIN_FIRST_T), false);
            //Ssd1306CommandHandlerDrawBox(&dev, 2, 10, 128, 52, false);
            vTaskDelay(1000 / portTICK_RATE_MS);
            clear_screen();
            device_data.operation_mode_screen = 1;
            break;
        case USER_INACTIVE:
            clear_screen();
            Ssd1306CommandHandlerDisplayText(&dev, 4, USER_INACTIVE_T, strlen(USER_INACTIVE_T), false);
            //Ssd1306CommandHandlerDrawBox(&dev, 2, 10, 128, 52, false);
            vTaskDelay(1000 / portTICK_RATE_MS);
            clear_screen();
            device_data.operation_mode_screen = 1;
            break;
        case DUPLICATE_CARD_SCANNED:
            clear_screen();
            Ssd1306CommandHandlerDisplayText(&dev, 3, DUPLICATE_T, strlen(DUPLICATE_T), false);
            Ssd1306CommandHandlerDisplayText(&dev, 5, CARD_SCANNED_T, strlen(CARD_SCANNED_T), false);
            //Ssd1306CommandHandlerDrawBox(&dev, 2, 10, 128, 52, false);
            vTaskDelay(1000 / portTICK_RATE_MS);
            clear_screen();
            device_data.operation_mode_screen = 1;
            break;
        case OFFLINE_MODE_ENABLED:
            clear_screen();
            Ssd1306CommandHandlerDisplayText(&dev, 3, "  Offline Mode", 15, false);
            //Ssd1306CommandHandlerDrawBox(&dev, 2, 10, 128, 52, false);
            vTaskDelay(1000 / portTICK_RATE_MS);
            clear_screen();
            device_data.operation_mode_screen = 1;
            break;
        case MSG_SUCCESS_CRED:
            clear_screen();
            Ssd1306CommandHandlerDisplayText(&dev, 3, CRD_CARD_T, strlen(CRD_CARD_T), false);
            Ssd1306CommandHandlerDisplayText(&dev, 5, SUCCESSFULL_T, strlen(SUCCESSFULL_T), false);
            //Ssd1306CommandHandlerDrawBox(&dev, 2, 10, 128, 52, false);
            vTaskDelay(1000 / portTICK_RATE_MS);
            clear_screen();
            device_data.operation_mode_screen = 1;
            break;
        case MSG_WAITING:
            // clear_screen();
            // Ssd1306CommandHandlerDisplayText(&dev, 3, DEVICE_WAITING_SERVER1, strlen(DEVICE_WAITING_SERVER1), false);
            // Ssd1306CommandHandlerDisplayText(&dev, 5, DEVICE_WAITING_SERVER2, strlen(DEVICE_WAITING_SERVER2), false);
            // //Ssd1306CommandHandlerDrawBox(&dev, 2, 10, 128, 52, false);
            // vTaskDelay(1000 / portTICK_RATE_MS);
            // clear_screen();

            display_blank_box8x8(OLED_INTERNET_LOGO_XPOS, OLED_INTERNET_LOGO_YPOS);
            //device_data.operation_mode_screen = 3;

            break;
        case MSG_CURRENT_SCANNED_CARD:
            clear_screen();
            Ssd1306CommandHandlerDisplayText(&dev, 3, CARD_SCANNED_T, strlen(CARD_SCANNED_T), false);
            //Ssd1306CommandHandlerDrawBox(&dev, 2, 10, 128, 52, false);
            vTaskDelay(700 / portTICK_RATE_MS);
            clear_screen();
            device_data.operation_mode_screen = 3;
            break;
        case MSG_SAVE_CARD_FRAM:
            clear_screen();
            Ssd1306CommandHandlerDisplayText(&dev, 3, CARD_SAVE_T, strlen(CARD_SAVE_T), false);
            Ssd1306CommandHandlerDisplayText(&dev, 5, CARD_SAVE_FRAM_T, strlen(CARD_SAVE_FRAM_T), false);
            //Ssd1306CommandHandlerDrawBox(&dev, 2, 10, 128, 52, false);
            vTaskDelay(1000 / portTICK_RATE_MS);
            clear_screen();
            device_data.operation_mode_screen = 3;
            break;
        case MSG_SEND_REC:
            clear_screen();
            Ssd1306CommandHandlerDisplayText(&dev, 3, SEND_REC_T_1, strlen(SEND_REC_T_1), false);
            Ssd1306CommandHandlerDisplayText(&dev, 5, SEND_REC_T_2, strlen(SEND_REC_T_2), false);
            //Ssd1306CommandHandlerDrawBox(&dev, 2, 10, 128, 52, false);
            vTaskDelay(1000 / portTICK_RATE_MS);
            clear_screen();
            device_data.operation_mode_screen = 3;
            break;
        case MSG_MEMORY_FULL:
            clear_screen();
            Ssd1306CommandHandlerDisplayText(&dev, 3, MEMORY_FULL_T, strlen(MEMORY_FULL_T), false);
            //Ssd1306CommandHandlerDrawBox(&dev, 2, 10, 128, 52, false);
            vTaskDelay(1000 / portTICK_RATE_MS);
            clear_screen();
            device_data.operation_mode_screen = 3;
            break;
        case MSG_NONE:
            break;
        default:
            break;
    }
    device_data.lcd_msg_flag = MSG_NONE;
}
// void convert_time(float total_minutes, int *hours, int *minutes, int *seconds)
// {
//     int total_seconds = (int)round(total_minutes * 60);  // Convert total minutes to total seconds

//     *hours = total_seconds / 3600;  // Calculate hours
//     total_seconds %= 3600;          // Remaining seconds after extracting hours

//     *minutes = total_seconds / 60;  // Calculate minutes
//     *seconds = total_seconds % 60;  // Remaining seconds after extracting minutes
// }
static void oled_task()
{
    // static bool message_flag = false;
    display_t prev_Display = {0x00};
    if (!device_data.isProgrammerDev)
    {
        get_I2c_lock(NULL);
        display_loading_screen();
        return_I2c_lock(NULL);  //* Unlocked
    }
    while (1)
    {
        // ============= PAGE PROGRAMMER ===================
        // ESP_LOGD("DISPLAY", " BEFORE device_data.unit_produce %d: device_data.temp_bundle_size %d ", device_data.unit_produce, device_data.temp_bundle_size);
        // ESP_LOGD("DISPLAY", " BEFORE device_data.lcd_data.unitProduce %s: device_data.lcd_data.bundleSize %s ", device_data.lcd_data.unitProduce, device_data.lcd_data.bundleSize);
        sprintf(display.devIP, lcd.devIP, (device_data.is_wifi_connected) | (device_data.isProgrammerDev) ? device_data.devIP : "           ");
        sprintf(display.devMAC, lcd.scanCard, mac2string(device_data.deviceUId));
        // ============= PAGE ONE ====================
        sprintf(display.user, lcd.user, (device_data.login_status == LOGIN_STATUS) ? device_data.lcd_data.userSNO : "");

        sprintf(display.order, lcd.order, (device_data.process_status == ANY_PROCESS) ? device_data.lcd_data.orderId : "           ");
        sprintf(display.oper, lcd.oper, (device_data.process_status == ANY_PROCESS) ? device_data.lcd_data.opId : "           ");
        sprintf(display.mach, lcd.mach, device_data.lcd_data.machineId);
        sprintf(display.pieces, lcd.pieces, (device_data.login_status == LOGIN_STATUS) ? device_data.lcd_data.unitProduce : "           ");
        sprintf(display.bundle_size, lcd.bundle_size, (device_data.login_status == LOGIN_STATUS) ? device_data.lcd_data.bundleSize : "           ");
        // sprintf(display.bundle_n_pieces, "%s/%s", (true) ? " 28" : " ", (true) ? "2457" : " ");
        //sprintf(display.bundle_n_pieces, "%*s / %-*s", 6, (device_data.login_status == LOGIN_STATUS) ? device_data.lcd_data.bundleSize : " ", 6, (device_data.login_status == LOGIN_STATUS) ? device_data.lcd_data.unitProduce : " ");
        sprintf(display.bundle_n_pieces, " %s/%s", (device_data.login_status == LOGIN_STATUS) ? device_data.lcd_data.bundleSize : " ", (device_data.login_status == LOGIN_STATUS) ? device_data.lcd_data.unitProduce : " ");
        sprintf(display.bnp_footer, "  Bundle/Sum");
        // sprintf(display.power, lcd.power, device_data.energy_parameter.power);
        // sprintf(display.current, lcd.current, device_data.energy_parameter.current);
        // sprintf(display.voltage, lcd.voltage, device_data.energy_parameter.volts);
        // sprintf(display.apparent_power, lcd.apparent_power, getApparentPower());
        // sprintf(display.power_factor, lcd.power_factor, getPowerfactor());
        // sprintf(display.reactive_power, lcd.reactive_power, calculateReactivePower());
        // sprintf(display.activeNeedle, lcd.activeNeedle, device_data.energy_parameter.total_active_needle);
        // sprintf(display.energy, lcd.energy, device_data.energy_parameter.total_energy_kwh);
        sprintf(display.firmwareVersion, lcd.firmwareVersion, device_data.credentials.firmware_version);
        sprintf(display.storeTotalCards, lcd.storeTotalCards, fram_config.pending_event);
        get_I2c_lock(NULL);  //* Locked
        if (device_data.isProgrammerDev)
        {
            vTaskDelay(500 / portTICK_RATE_MS);
            if (!device_was_in_prog)
            {
                clear_screen();
            }
            programmer_display(&prev_Display);
            device_was_in_prog = true;
        }
        else
        {
            if (device_data.lcd_msg_flag != MSG_NONE)
            {

                clear_data();
                // message_flag = true;
                display_messages();
                return_I2c_lock(NULL);
                continue;
            }
            // if (message_flag)
            // {
            //     message_flag = false;
            //     clear_data();
            // }
            // display_epteck_name();
            if (device_data.is_wifi_connected)
            {
                display_wifi_connected();
            }
            else
            {
                display_wifi_not_connected();
            }
            if ((device_data.is_access_token_received) && (device_data.is_socket_connected))
            {
                display_internet_ok();
            }
            else
            {
                display_internet_down(OLED_INTERNET_LOGO_XPOS, OLED_INTERNET_LOGO_YPOS);
            }

            if (device_was_in_prog)
            {
                vTaskDelay(500 / portTICK_RATE_MS);
                clear_data();
                device_was_in_prog = false;
            }
            else if (screenChangeCardScanned)
            {
                clear_data();
                screenChangeCardScanned = false;
            }
            operation_display(&prev_Display);
        }

        //Ssd1306CommandHandlerDrawLine(&dev, 13, 53, 121, 53, false);
        return_I2c_lock(NULL);  //* Unlocked
        if (device_data.is_time_fetched_from_server == true)
        {
            tdisplay = true;
        }
        if (tdisplay == true)
        {
            rtc_display_time();
        }

        //txt_display("this is the exceptional message from server");
        vTaskDelay(1000 / portTICK_RATE_MS);
    }
}

static void screen_change_task()
{
    TickType_t lastWakeTime = xTaskGetTickCount();

    const TickType_t delayScreen1 = pdMS_TO_TICKS(5000);  // 20 sec
    const TickType_t delayOther   = pdMS_TO_TICKS(5000);   // 10 sec

    while (1)
    {
        // Check if a notification is received (no delay)
        if (ulTaskNotifyTake(pdTRUE, 0))
        {
            device_data.operation_mode_screen = 1;
            //ESP_LOGI("screen", "Notification → Screen reset to 1");
        }
        else
        {
            TickType_t currentDelay = (device_data.operation_mode_screen == 1)
                                          ? delayScreen1
                                          : delayOther;

            // Wait the exact delay for this screen
            vTaskDelayUntil(&lastWakeTime, currentDelay);

            // Now time to change the screen
            device_data.operation_mode_screen++;
            screenChangeCardScanned = true;

            if (device_data.operation_mode_screen > 3)
                device_data.operation_mode_screen = 1;

            // ESP_LOGI("screen", "Auto-changed to screen %d", device_data.operation_mode_screen);
        }
    }
}
esp_err_t rtc_display_time(void)
{
    time_t now_epoch = time(NULL);
    struct tm now;
    localtime_r(&now_epoch, &now);

    char date_buffer[32];
    snprintf(date_buffer, sizeof(date_buffer), "%02d-%02d-%04d",
             now.tm_mday, now.tm_mon + 1, 1900 + now.tm_year);

    char time_buffer[8];
    snprintf(time_buffer, sizeof(time_buffer), "%02d:%02d",
             now.tm_hour, now.tm_min);

    get_I2c_lock(NULL);


    // ===== Draw big digital time in middle (scale=2) =====
    Ssd1306CommandHandlerDisplayTextatPosition(&dev, 7, 10, time_buffer,
                                               strlen(time_buffer), false);

    // ===== Draw date below the time =====
    Ssd1306CommandHandlerDisplayTextatPosition(&dev, 7, 60,
                                               date_buffer, strlen(date_buffer), false);

    Ssd1306CommandHandlerShowBuffer(&dev);
    return_I2c_lock(NULL);

    return ESP_OK;
}


static void ssid_1306_init(void)
{
    Ssd1306ProtocolHandlerMasterInit(&dev, CONFIG_SDA_GPIO, CONFIG_SCL_GPIO, CONFIG_RESET_GPIO);
    Ssd1306CommandHandlerInit(&dev, 132, 64);
    Ssd1306CommandHandlerClearScreen(&dev, false);
    Ssd1306CommandHandlerContrast(&dev, 0xff);
}
void lcd_init()
{
    ssid_1306_init();
    xTaskCreatePinnedToCore(screen_change_task, "screen_change_task", 1024 * 4, NULL, CONFIG_TASK_DEFAULT_PRIORITY - 3, &xLcdChangeTask, 1);
    xTaskCreatePinnedToCore(oled_task, "oled_task", 1024 * 10, NULL, CONFIG_TASK_DEFAULT_PRIORITY - 2, NULL, 1);
}
