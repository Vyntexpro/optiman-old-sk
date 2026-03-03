#ifndef MAIN_PCF8563_H_
#define MAIN_PCF8563_H_

#include "driver/i2c.h"
#include <stdbool.h>
#include <time.h>

#include "i2cdev.h"

#define PCF8563_ADDR 0x51  //!< I2C address

#define PCF8563_ADDR_STATUS1 0x00
#define PCF8563_ADDR_STATUS2 0x01
#define PCF8563_ADDR_TIME    0x04
#define PCF8563_ADDR_ALARM   0x0B
#define PCF8563_ADDR_CONTROL 0x02
#define PCF8563_ADDR_TIMER   0x10

/**
 * @brief BCD conversion to Decimal  
 * 
 * @param val 
 * @return uint8_t 
 */
uint8_t bcd2dec(uint8_t val);
/**
 * @brief Decimal to BCD conversion
 * 
 * @param val 
 * @return uint8_t 
 */
uint8_t dec2bcd(uint8_t val);
/**
 * @brief Initializes the RTC peripheral
 * 
 * @param dev 
 * @return esp_err_t 
 */
esp_err_t pcf8563_init_desc(i2c_dev_t *dev);
esp_err_t pcf8563_reset(i2c_dev_t *dev);
/**
 * @brief Set RTC time 
 * 
 * @param dev 
 * @param time 
 * @return esp_err_t 
 */
esp_err_t pcf8563_set_time(i2c_dev_t *dev, struct tm *time);
/**
 * @brief Get RTC Time
 * 
 * @param dev 
 * @param time 
 * @return esp_err_t 
 */
esp_err_t pcf8563_get_time(i2c_dev_t *dev, struct tm *time);
#endif /* MAIN_PCF8563_H_ */
