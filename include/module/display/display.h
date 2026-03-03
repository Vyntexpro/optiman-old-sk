
#ifndef _DISPLAY_H
#define _DISPLAY_H

#define PROGRAMMER_SCREEN_HEADER     "IP & MAC    "
#define PROGRAMMER_SCREEN_IP_ADRESS  "IP:              "
#define PROGRAMMER_SCREEN_MAC_ADRESS "MAC:             "
// #define PROGRAMMER_SCREEN_FW_VERSION "  FW VERSION"
#define PROGRAMMER_SCREEN_FW_VERSION1 "   -FIRMWARE-   "
#define PROGRAMMER_SCREEN_FW_VERSION2 "   GENERATION   "

#define LOADINGSCREENHEADER1 "  OPTIMAN"
#define LOADINGSCREENHEADER "     OPTIMAN    "
#define LOADINGSCREENHEADER2 "Designed by CARE@IUB"
#define LOADINGSCREENHEADER3 "    Starting"

#define INVALID_T              "  Invalid "
#define CARD_SCANNED_T         "  Card Scanned  "
#define CRD_CARD_T             " Cardential Card "
#define SUCCESSFULL_T          "  Successfully"
#define DEVICE_UPDATED_T       " Server Updated "
#define SUCCESSFULL_TU         " Successfully "
#define UNREGISTER_T           "  Unregistered "
#define DEVICE_T               "    Device"
#define NOT_ASSIGNED_T         "  Not Assigned"
#define INVALID_LOGIN_T        "  Invalid Login"
#define BUNDLE_INAVTIVE_T      "  Bundle Inactive"
#define INVALID_CARD_T         "  Invalid Card"
#define NOT_ALLOWED_T          "  Not Allowed"
#define SESSION_EXPIRES_T      "  Session Expire"
#define COMPLETED_T            "  Completed"
#define PREVIOUS_T             "  Previous"
#define OPERATION_T            "  Operation"
#define REQUIRED_T             "  Required"
#define ALREADY_LOGIN_T        "  Already Login"
#define LOGIN_FIRST_T          "  Login First"
#define USER_INACTIVE_T        "  User Inactive"
#define DUPLICATE_T            "  Duplicate"
#define ACTIVE_NEEDLE_TIME_T   " <<Needle Time>>"
#define HOUR_MINUTES_SECONDS_T "    HH:MM:SS"
#define DEVICE_WAITING_SERVER1 "SERVER RESPONSE "
#define DEVICE_WAITING_SERVER2 "   AWAITED     "
#define DATA_STORED_T          " -- Records --  "
#define CARD_SAVE_T            " Card Recorded "
#define CARD_SAVE_FRAM_T       "   in Device   "
#define SEND_REC_T_1           " Sending Records "
#define SEND_REC_T_2           "    to Server    "
#define MEMORY_FULL_T          "  Memory Full   "





#define SPACES " "
#define SMARTKNIT_REV6
#ifdef SMARTKNIT_REV5
#define CONFIG_SCL_GPIO   22
#define CONFIG_SDA_GPIO   21
#define CONFIG_RESET_GPIO 15

#elif defined(SMARTKNIT_REV6)
#define CONFIG_SCL_GPIO   9
#define CONFIG_SDA_GPIO   8
#define CONFIG_RESET_GPIO 15

#endif


typedef struct
{
    // ============= Operation Page ===================
    const char *firmwareVersion;
    const char *user;
    const char *order;
    const char *oper;
    const char *mach;
    const char *pieces;
    const char *bundle_size;
    const char *server;
    const char *power;
    const char *voltage;
    const char *energy;
    const char *current;
    const char *power_factor;
    const char *reactive_power;
    const char *apparent_power;
    const char *activeNeedle;
    const char *invalid;
    const char *pgOne;
    const char *pgOneColor;
    const char *programmer;
    // ============= PAGE PROGRAMMER ===================
    const char *devIP;
    const char *scanCard;
    const char *devMAC;
    const char *logs;
    const char *dim;
    const char *sleep;
    //============= Records display ===================
    const char *lastStoredCard;
    const char *storeTotalCards;
} lcd_t;

typedef struct
{
    // ============= PAGE ONE ===================
    char firmwareVersion[50];
    char user[60];
    char order[60];
    char oper[60];
    char mach[50];
    char pieces[60];
    char bundle_size[60];
    char bundle_n_pieces[60];
    char bnp_footer[60];
    char server[100];
    char power[60];
    char voltage[60];
    char current[60];
    char energy[60];
    char activeNeedle[60];

    char power_factor[60];
    char reactive_power[60];
    char apparent_power[60];
    char programmer[200];

    // ============= PAGE PROGRAMMER ===================
    char devIP[60];
    char scanCard[60];
    char devMAC[60];
    char sleep[40];
    char lastStoredCard[60];
    char storeTotalCards[60];

} display_t;


display_t display;
static const lcd_t lcd = {
    // ============= PAGE ONE ===================
    .user            = "%s",
    .pieces          = "Sum  PMQ: %s",
    .bundle_size     = "CurrentPMQ:%s",
    .order           = " Order ID: %s",
    .oper            = " Oper. ID: %s",
    .mach            = " Mach. ID: %s",
    .power           = "ActPwr(W):%.2f",
    .voltage         = "Volt(V)  :%.2f",
    .current         = "Crnt(A)  :%.2f",
    .apparent_power  = "ApPwr(VA):%.2f",
    .reactive_power  = "RPwr(VAR):%.2f",
    .energy          = "Ut(kwh):%.2f",
    .power_factor    = "PowerFct:%.2f",
    .activeNeedle    = "    %s",
    .firmwareVersion = "    %s",
    // ============= PAGE PROGRAMMER ===================
    .devIP    = "  %s",
    .scanCard = "%s",
    .lastStoredCard = "No. %s",
    .storeTotalCards= " Stored: %d"
};

/**
 * @brief Initializes the IIC interface for seamless communication 
 *        with the OLED display module.
 */
void lcd_init();
void setLastStoredCard(uint8_t *cardUID,size_t uidLen );
esp_err_t txt_display(const char *txt);

#endif /* _DISPLAY_H */