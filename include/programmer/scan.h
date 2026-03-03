#ifndef _SCAN_H_
#define _SCAN_H_

/**
 * @brief wifi_scan() this function disconnects the ESP to Scan for available wifi interfaces available. It calls another
 * function CreateScanJsonPacket() to save the found wifis in a json packet. it is used in the web server scan api
 * @param None
 * @return None
 */
void wifi_scan(void);

extern char *scan_list;  // to use it in web server /api/scan

#endif  //_SCAN_H_