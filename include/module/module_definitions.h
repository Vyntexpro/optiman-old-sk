#ifndef MODULE_DEFINITIONS_H_
#define MODULE_DEFINITIONS_H_
// STD LIB
#include "stdint.h"
// ESP IDF LIB
#include "driver/gpio.h"
// LOCAL LIB
#include "buzzer/buzzer.h"
#include "energy_meter/hlw8032.h"
#include "led/led.h"
#include "rfid/rfid.h"
#include "seven_segment/seven_segment.h"

#include "display/display.h"
#include "fram/fram.h"
#include "rgb_led/rgb_led.h"
#define CARD_ID_SIZE   5
#define DEVICE_ID_SIZE 6

typedef enum
{
    INVALID_FLAG,
    LOGIN_FLAG,
    UNIT_CARD_FLAG,
    LOGOUT_FLAG,
    PROCESS_FLAG,
    PROCESS_CANCEL_FLAG,
    NONE_FLAG
} led_buzz_flag_t;

typedef enum
{
    INVALID_CARD,
    LOGIN_CARD,
    OPERATION_CARD,
    PROCESS_CARD,
    NONE_CARD
} card_type_t;

typedef enum
{
    LOGOUT_STATUS         = 0,
    LOGIN_STATUS          = 1,
    ALREADY_LOGING_STATUS = 4,
    NONE_STATUS
} login_status_t;

typedef enum
{
    NO_PROCESS,
    ANY_PROCESS,
    NONE_PROCESS
} process_status_t;


typedef struct
{
    card_type_t card_type;
    uint8_t prevScannedCard[CARD_ID_SIZE];
    uint8_t currScannedCard[CARD_ID_SIZE];
    uint8_t currProcessCard[CARD_ID_SIZE];
    uint8_t currUnitCard[CARD_ID_SIZE];
    uint8_t currLoginCard[CARD_ID_SIZE];
} card_data_t;


#endif  //MODULE_DEFINITIONS_H_