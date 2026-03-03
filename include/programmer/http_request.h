
#ifndef HTTP_REQUEST_H_
#define HTTP_REQUEST_H_

#include <esp_event.h>
#include <esp_http_server.h>
#include <stdint.h>


extern uint8_t wifiStatus;  // wifi status for led blinking
/**
 * @brief Start Webserver
 * 
 * @return httpd_handle_t 
 */
httpd_handle_t start_webserver(void);
/**
 * @brief Handle Disconnect Event of wifi connection
 * 
 * @param arg 
 * @param event_base 
 * @param event_id 
 * @param event_data 
 */
void disconnect_handler(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data);
/**
 * @brief Handle Connect Event of Wifi Connection
 * 
 * @param arg 
 * @param event_base 
 * @param event_id 
 * @param event_data 
 */
void connect_handler(void *arg, esp_event_base_t event_base,
                     int32_t event_id, void *event_data);

#endif  //HTTP_REQUEST_H_