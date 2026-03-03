#ifndef _FRAM_H
#define _FRAM_H
#include "stdbool.h"

#include "fram/fram_bts.h"

#include "semaphore_mutex.h"
/**
 * @brief Get Card UID and time stamp into the FRAM
 * 
 * @param event_data 
 * @param timestamp 
 */
void RetriveHistoryDataFromFram(uint8_t *event_data, uint64_t *timestamp);
/**
 * @brief Save Card UID and time stamp into the FRAM
 * 
 * @param event_data 
 * @param time_stamp 
 */
void SaveHistoryDataToFram(uint8_t *event_data, uint64_t *time_stamp);
/**
 * @brief Set the Firmware Version object
 * 
 * @param firmwareversion 
 */
void SetFirmwareVersion(char *firmwareversion);
/**
 * @brief Get the Firmware Version object
 * 
 * @param firmwareversion Frmware version of the device
 */
void GetFirmwareVersion(char *firmwareversion);
/**
 * @brief Set the Ip Address object
 * 
 * @param ip IP address of the device
 */
void SetIpAddress(char *ip);
/**
 * @brief Get the Ip Address object
 * 
 * @param ip 
 */
void GetIpAddress(char *ip);
/**
 * @brief Get the Credential 
 * 
 * @param ssid SSID of the AP
 * @param password Password of the AP 
 */
void GetWifiCredential(char *ssid, char *password);
/**
 * @brief Set the Credential 
 * 
 * @param ssid SSID of the AP
 * @param password Password of the AP 
 */
void SetWifiCredential(char *ssid, char *password);
/**
 * @brief CHECK IF THE FRAM initialized or not 
 * 
 * @return true on success 
 * @return false on failure
 */
bool CheckCRC(void);
/**
 * @brief read or write history count 
 * 
 * @param read_write 
 */
void PerformNvsFramParameter(bool read_write);
/**
 * @brief Save LOGIN card UID 
 * 
 * @param loginUID 
 */
void SaveLoginCardUID(uint8_t *loginUID);
/**
 * @brief Get CR-Card UID (5 bytes) from FRAM
 * 
 * @param crUID pointer to 5-byte array
 */
void GetCRCardUID(uint8_t *crUID);
/**
 * @brief Get the Login Card U I D object
 * 
 * @param loginUID 
 */
void GetLoginCardUID(uint8_t *loginUID);
/**
 * @brief Save Login status
 * 
 * @param status 
 */
/**
 * @brief Save CR-Card UID (5 bytes) into FRAM
 * 
 * @param crUID pointer to 5-byte array
 */
void SaveCRCardUID(uint8_t *crUID);
void SaveLoginStatus(uint8_t *status);
/**
 * @brief Get the Login Status object
 * 
 * @param status 
 */
void GetLoginStatus(uint8_t *status);
/**
 * @brief Save Login card UID
 * 
 * @param status 
 */
void SaveLoginUserID(uint8_t *status);
/**
 * @brief Get the Login User I D object
 * 
 * @param status 
 */
void GetLoginUserID(uint8_t *status);
/**
 * @brief Convert Float to Byte Array
 * 
 * @param floatValue 
 * @param byteArray 
 */
void floatToByteArray(float floatValue, uint8_t byteArray[]);
/**
 * @brief Convert Byte Array to float
 * 
 * @param byteArray 
 * @return float 
 */
float byteArrayToFloat(uint8_t byteArray[]);
/**
 * @brief Save Energy Into FRAM
 * 
 * @param energy 
 */
void SaveEnergyValue(float *energy);
/**
 * @brief Get the Energy from FRAM
 * 
 * @param energy 
 */
void GetEnergyValue(float *energy);
/**
 * @brief Save Needle Time into FRAM
 * 
 * @param energy 
 */
void SaveNeedleTime(float *energy);
/**
 * @brief Get the Needle Time from FRAM
 * 
 * @param energy 
 */
void GetNeedleTime(float *energy);
/**
 * @brief Set and Get the credential flag
 * 
 * @param flag 
 * @param value 
 * @return * void 
 */
void CredentialFlag(uint8_t *flag, bool value);
#endif  //_FRAM_H