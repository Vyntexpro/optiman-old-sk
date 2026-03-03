#ifndef RTC_H_
#define RTC_H_
#define CURRENT_TIME_UNIX   (1703572610)
#define RTC_SYNC_TIME_DELAY (2000)
#define RTC_TASK_TIME_DELAY (10000)
/**
 * @brief Get Time from RTC registers
 * 
 * @param time unix time
 * @return true on success
 * @return false on failure 
 */
bool rtc_get_time(uint64_t *time);
/**
 * @brief Set the RTC time
 * 
 */
void rtc_set_time();
/**
 * @brief Check if RTC is plugged in or not
 * 
 * @param time 
 */
void is_rtc_plugged(uint64_t time);
/**
 * @brief Create RTC Task
 * 
 */
void rtc_task();
/**
 * @brief Get the time from server object
 * 
 * @param unix_time_s 
 * @param unix_time_us 
 */
void setting_system_time_from_server(uint64_t unix_time_s, uint64_t unix_time_us);

#endif