#ifndef RGB_LED_H
#define RGB_LED_H

#include "stdint.h"

//* Indication of RGB LED
#define NETWORK_INDICATION    0
#define USER_LOGIN_INDICATION 1
#define STATUS_INDICATION     2
#define BLINKING_PATTERN      3
#define RMT_TX_CHANNEL        RMT_CHANNEL_0
#define SMARTKNIT_REV6
#ifdef SMARTKNIT_REV5

#define RGB_PIN 4

#elif defined(SMARTKNIT_REV6)

#define RGB_PIN 48

#endif
#define TOTAL_COLOR  7
#define TOTAL_STATUS 10

typedef enum
{
    WHITE,
    RED,
    GREEN,
    BLUE,
    YELLOW,
    NONE_COLOR,
    ORANGE
} rgb_color_t;
typedef enum
{
    STATUS_LED_SUCCESS,
    STATUS_LED_FAILURE,
    STATUS_LED_NORMAL,
    USER_LOGIN_LED,
    USER_LOGOUT_LED,
    NETWORK_AVAILABLE_LED,
    NETWORK_UNAVAILABLE_LED,
    NETWORK_OFFLINE_LED,
    NONE,
    PROGRAMMER
} rgb_color_status_t;
typedef struct
{
    uint8_t r;
    uint8_t g;
    uint8_t b;
} rgb_data_t;
typedef struct
{
    int frequency;
    int duration;
} blinking_param_t;
typedef struct
{
    rgb_data_t color[TOTAL_STATUS];
    blinking_param_t blinking_param[BLINKING_PATTERN];
    uint8_t brightness;
} LEDConfig_t;

extern rgb_data_t rgb_scheme[TOTAL_COLOR];
extern LEDConfig_t LEDConfig;
/**
 * @brief Initializes the RGB LED strip.
 */
void rgb_led_init();
void rgb_set_color(rgb_color_status_t color, uint8_t led_number);

#endif /* RGB_LED_H */
