#ifndef LED_H_
#define LED_H_

#define WIFI_INDICATION_LED_PIN 18
#define USER_LOGIN_LED_PIN      19
#define ON                      1  // ON state
#define OFF                     0  // OFF state
#define LED_TASK_STACK_SIZE     1024 * 2
/**
 * @brief Initializes the LED pins and creates a task for LED control.
 */
void led_init();

#endif /* LED_H_ */