#ifndef F_RAM_BTS_H
#define F_RAM_BTS_H

#include "stdint.h"

#define FRAM_DEPTH           1024
#define OFFLINE_HISTORY_SIZE 400

#define FRAM_ADDR_R               0b10100001 /* FRAM READ DEVICE ADDRESS */
#define FRAM_ADDR_W               0b10101000 /* FRAM WRITE DEVICE ADDRESS */
#define I2C_MASTER_RX_BUF_DISABLE 0
#define I2C_MASTER_TX_BUF_DISABLE 0

/* User-defined application-level functions
 * -------------------------------------------------------*/

/**
 * @brief Writes data to FRAM using I2C protocol.
 * 
 * @param reg_write_addr Address to write to.
 * @param data Data to be written.
 * @param no_of_bytes_to_write Number of bytes to write.
 * @return uint8_t Status of the operation.
 */
uint8_t fram_write(const uint16_t *reg_write_addr,
                   uint8_t *data, uint8_t no_of_bytes_to_write);

/**
 * @brief Reads data from FRAM using I2C protocol.
 * 
 * @param reg_read_addr Address to read from.
 * @param read_buff Buffer to store read data.
 * @param no_of_bytes_to_read Number of bytes to read.
 * @return uint8_t Status of the operation.
 */
uint8_t fram_read(const uint16_t *reg_read_addr,
                  uint8_t *read_buff, uint8_t no_of_bytes_to_read);

typedef struct
{
    uint16_t write_pointer;
    uint16_t read_pointer;
    uint16_t pending_event;
} fram_config_t;

extern fram_config_t fram_config;

#endif  // F_RAM_BTS_H
