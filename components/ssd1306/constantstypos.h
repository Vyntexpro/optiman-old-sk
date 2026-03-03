#ifndef CONSTANTS_TYPOS_H
#define CONSTANTS_TYPOS_H

typedef enum
{
    SCROLL_RIGHT = 1,
    SCROLL_LEFT  = 2,
    SCROLL_DOWN  = 3,
    SCROLL_UP    = 4,
    SCROLL_STOP  = 5
} ssd1306_scroll_type_t;

typedef enum
{
    KINTERNET,
    KNOINTERNET,
    KWIFICONNECTED,
    KWIFIDISCONNECTED,
    KAPMODE,
    KSTAMODE,
    KERRORLOGO,
    KNOERRORLOGO,
} modes;

typedef struct
{
    char buffa[20];
    char buffb[20];
    char buffc[20];
} param_buff_t;

enum NO_OF_ERRORS
{
    kNoError,
    kOneError,
    kTwoErrors,
};
#define OLED_WIFI_LOGO_XPOS     112
#define OLED_WIFI_LOGO_YPOS     0
#define OLED_INTERNET_LOGO_XPOS 104
#define OLED_INTERNET_LOGO_YPOS 0
#define OLED_AP_LOGO_XPOS       88
#define OLED_AP_LOGO_YPOS       0
#define OLED_ERROR_LOGO_XPOS    80
#define OLED_ERROR_LOGO_YPOS    0
#define OLED_UNIT_LOGO_XPOS     104
#define OLED_UNIT_LOGO_YPOS     56

#define OLED_LOADINGBAR_START_XPOS 44
#define OLED_LOADINGBAR_START_YPOS 24

#define SCL_GPIO       22
#define SDA_GPIO       21
#define RESET_GPIO     2
#define startPage      5
#define endPage        2
#define MAX_LINE_CHARS 18
#endif