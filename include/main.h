#ifndef MAIN_H_
#define MAIN_H_

#include "module/module_definitions.h"
#include "stdbool.h"
#include "stdint.h"
#include "string.h"
#include <stdlib.h>


#define ACCESS_TOKEN_SIZE 500
#define DEVICE_IP_ADRESS  20
#define MAC_SIZE          6
#define CARD2STR(a)       (a)[0], (a)[1], (a)[2], (a)[3], (a)[4]
#define CARDSTR           "%02d%02d%02d%02d%02d"

typedef enum
{
    MSG_DUMMY,
    MSG_NONE,
    MSG_INVALID_CARD,
    MSG_REPEAT_CARD,
    MSG_SERVER_RESP,
    MSG_SUCCESS,
    UNREGISTERED_DEVICE,
    DEVICE_NOT_ATTACHED,
    INVALID_LOGIN,
    BUNDLE_NOT_ACTIVATED,
    BUNDLE_CARD_NOT_FOUND,
    CARD_NOT_ALLOWED,
    PREVIOUS_OPERATION_REQUIRED,
    ALREADY_COMPLETED,
    USER_VALIDITY_EXPIRED,
    DUPLICATE_CARD_SCANNED,
    USER_ALREADY_LOGIN,
    LOGIN_FIRST,
    USER_INACTIVE,
    OFFLINE_MODE_ENABLED,
    MSG_SUCCESS_CRED,
    MSG_WAITING,
    MSG_CURRENT_SCANNED_CARD,
    MSG_SAVE_CARD_FRAM,
    MSG_SEND_REC,
    MSG_MEMORY_FULL
} lcd_msg_t;
typedef enum
{
    DEVICE_UNREGISTERED_FLAG = 0,
    DEVICE_UNASSIGNED_FLAG,
    READY_TO_SCAN,
    SUCCESSFUL_SCAN_FLAG,
    ERROR_SCAN_FLAG,
    TRIP_ERROR_FLAG,
    SUCCESSFUL_SCAN_CRED_FLAG,
    JUST_SCAN_CARD,
    SAVED_IN_FRAM
} rgb_led_flag_t;
typedef enum
{
    USER_SCREEN = 1,
    ORDER_SCREEN,
    STOREDCARD_SCREEN,
    ENERGY_SCREEN,
    NEEDLE_TIME_SCREEN,
    FW_VERSION_SCREEN,
    TRIP_SCREEN
} operation_mode_screen_t;
typedef struct
{
    char userSNO[20];
    char machineId[20];
    char opId[20];
    char orderId[20];
    char bundleSize[20];
    char earning[20];
    char unitProduce[20];

    char power[20];
    int lcdBrightness;
    int onOffCtrlDevice;
    bool lcd_halt_flag;

} lcd_data_t;
typedef struct
{
    char wifi_ssid[32];
    char wifi_password[32];
    char server_ip[20];
    char firmware_version[20];
    uint8_t cr_card[5];
} credentials_t;

typedef struct
{
    float volts;
    float average_current;
    float current;
    float average_power;
    float power;
    float initial_current;
    float maximum_current;
    float total_energy_kwh;
    float active_needle_time;
    float prev_energy_kwh;
    bool is_reading_available;
    bool is_hlw_connected;
    char total_active_needle[20];
} energy_parameters_t;

typedef struct
{
    uint64_t unix_time;
    uint64_t unix_history_time;
    uint32_t free_heap;
    uint32_t heart_beat_task_time;
    uint32_t operator_non_activity_time;
    int16_t api_resp;
    int16_t isProgrammerDev;
    uint16_t counter;
    uint8_t deviceUId[MAC_SIZE];
    credentials_t credentials;
    login_status_t login_status;
    process_status_t process_status;
    led_buzz_flag_t led_buzz_flag;
    card_data_t card_data;
    lcd_data_t lcd_data;
    lcd_msg_t lcd_msg_flag;
    energy_parameters_t energy_parameter;
    operation_mode_screen_t operation_mode_screen;
    rgb_led_flag_t rgb_led_flag;
    char devIP[DEVICE_IP_ADRESS];
    char access_token[ACCESS_TOKEN_SIZE];
    bool is_access_token_received;
    bool just_woke_up_logout;
    bool just_woke_up_process_out;
    bool is_wifi_connected;
    bool is_internet_available;
    bool is_socket_connected;
    bool is_Online;
    bool is_wifi_reinit_required;
    uint8_t is_rgb_parameter_set_required;
    uint8_t is_buzzer_parameter_set_required;
    bool is_time_fetched_from_server;
    uint32_t temp_bundle_size;
    uint32_t unit_produce;
    bool is_soft_sp_server;
    bool is_api_respoce_waiting;
    char cur_card[10];
} device_data_t;

extern device_data_t device_data;
extern rgb_led_flag_t rgb_flag;

#endif  //MAIN_H_