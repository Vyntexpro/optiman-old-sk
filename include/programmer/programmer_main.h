#ifndef PROGRAMMER_MAIN_H_
#define PROGRAMMER_MAIN_H_

/**
 * @brief Main function for the programmer module.
 *
 * This function serves as the entry point for the programmer module. It performs the following steps:
 * 1. Initializes the non-volatile storage (NVS) flash.
 * 2. Initializes the network interface.
 * 3. Creates the default event loop.
 * 4. Initializes the mDNS service for network discovery.
 * 5. Initializes the Wi-Fi module.
 */
void programmer_main(void);

#endif