#ifndef BUZZER_H_
#define BUZZER_H_
//* STD LIBRARY
#include <stdbool.h>
#include <stdint.h>
//* IDF LIBRARY
#include "driver/ledc.h"
//* PLATFORM LIBRARY
#include "esp_log.h"

#define SMARTKNIT_REV6
#ifdef SMARTKNIT_REV5
#define BUZZER_PIN 25  // prototype 2.0
#define BUZZ_ON    1   // Buzzer ON state
#define BUZZ_OFF   0   // Buzzer OFF state


#elif defined(SMARTKNIT_REV6)
#define LEDC_TIMER     LEDC_TIMER_0
#define LEDC_MODE      LEDC_LOW_SPEED_MODE
#define LEDC_OUTPUT_IO (4)  // Define the output GPIO
#define LEDC_CHANNEL   LEDC_CHANNEL_0
#define LEDC_DUTY_RES  LEDC_TIMER_13_BIT  // Set duty resolution to 13 bits
#define LEDC_DUTY      (7000)             // Set duty to 50%. ((2 ** 13) - 1) * 50% = 4095
#define LEDC_FREQUENCY (2400)             // Frequency in Hertz. Set frequency at 5 kHz

#endif

#define BUZZER_STATUS     5  // buzzer status
#define BUZZER_STACK_SIZE 1024 * 4


typedef enum
{
    SUCCESS_BUZZER,
    FAILURE_BUZZER,
    INVALID_BUZZER,
    JUST_SCAN_BUZZER,
    SAVED_IN_FRAM_BUZZER
} buzzer_status_t;
typedef struct
{
    uint32_t buzzerDuration;
    uint32_t buzzerFrequency;
} buzzer_param_t;

extern buzzer_param_t buzzerParamConfig[BUZZER_STATUS];
/**
 * @brief Initializes the buzzer by configuring GPIO, setting mode, 
 *        and establishing a default state of off. Additionally, 
 *        creates a task for managing the buzzer.
 */
void buzzer_init();


#endif /* BUZZER_H_ */