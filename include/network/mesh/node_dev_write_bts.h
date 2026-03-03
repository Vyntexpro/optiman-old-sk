#ifndef NODE_DEV_WRITE_BTS_H_
#define NODE_DEV_WRITE_BTS_H_

#include "main.h"
#include "mesh/mesh_definitions.h"
#include "network/network_definitions.h"

/**
 * @brief Make a HTTP payload
 * 
 * @param api 
 * @param json_data 
 */
void make_http_payload(api_t api, char *json_data);
/**
 * @brief Decides what API should be called based on 'cardId', and some login
 * and operation flags
 * @param cardId card ID of scanned card
 */
api_t decide_api_to_call(uint8_t cardId[]);
/**
 * @brief Convert Mac Number into string for display data to LCD
 * 
 * @param mac 
 * @return char* 
 */
char *mac2string(uint8_t mac[]);
/**
 * @brief converr cardID from int to string for display data to LCD
 * 
 * @param cardId 
 * @return char* 
 */
char *card2string(uint8_t cardId[]);
/**
 * @brief Get the wifi mac object
 * 
 */
void get_wifi_mac(void);

#endif  //NODE_DEV_WRITE_BTS_H_