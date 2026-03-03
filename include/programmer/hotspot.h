#ifndef _HOTSPOT_H_
#define _HOTSPOT_H_


/**
 * @brief Wifi_STA() configures the STA mode. SSID and PSWD are updated in this function to connect ESP32 with other wifi's
 * @param None
 * @return None
 */
void Wifi_STA();
/**
 * @brief WifiInit it is a helper function that calls another function to initialize the Wifi in STA mode by loading
 * wifi credentials for the first time by allocating resources, It also initializes the web server event handlers
 * @param None
 * @return None
 */
void WifiInit();

#endif  // _HOTSPOT_H_