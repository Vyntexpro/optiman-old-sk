#include "driver/i2c.h"
#include "esp_log.h"

#include "fram/fram.h"
#include "semaphore_mutex.h"

bool ACK_CHECK_EN      = true;
uint8_t active_i2c_num = 0;

fram_config_t fram_config;
uint8_t fram_write(const uint16_t *reg_write_addr, uint8_t *data, uint8_t no_of_bytes_to_write)
{
    get_I2c_lock(NULL);
    // i2cSemaphoreTake(NULL);

    uint8_t write_addr[2] = {((reg_write_addr[0] >> 8) & 0x1F), reg_write_addr[0]};

    /*1st, 2nd, 3rd bits depend on external signal at A2, A1, A0 pins respectively
   * ---- 0th bit -> 0 (write), 1(read)*/
    const uint8_t device_addr_word = 0b10100000;

    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    // first, send device address (indicating write) & register to be written
    i2c_master_write_byte(cmd, device_addr_word, ACK_CHECK_EN);
    // send register we want
    i2c_master_write_byte(cmd, write_addr[0], ACK_CHECK_EN);  // address high byte
    i2c_master_write_byte(cmd, write_addr[1], ACK_CHECK_EN);  // address low byte
    // write the data
    i2c_master_write(cmd, data, no_of_bytes_to_write, ACK_CHECK_EN);
    i2c_master_stop(cmd);
    esp_err_t ret = i2c_master_cmd_begin(0, cmd, 1000 / portTICK_RATE_MS);
    i2c_cmd_link_delete(cmd);

    return_I2c_lock(NULL);

    return ret;
}

uint8_t fram_read(const uint16_t *reg_read_addr, uint8_t *data_buff, uint8_t no_of_bytes_to_read)
{
    get_I2c_lock(NULL);
    uint8_t read_addr[2] = {((reg_read_addr[0] >> 8) & 0x1F), reg_read_addr[0]};

    const uint8_t device_addr_word  = 0b10100000;
    const uint8_t device_addr_word1 = 0b10100001;

    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    // first, send device address (indicating write) & register to be read
    i2c_master_write_byte(cmd, device_addr_word, ACK_CHECK_EN);
    // send register we want
    i2c_master_write_byte(cmd, read_addr[0], ACK_CHECK_EN);  // address high byte
    i2c_master_write_byte(cmd, read_addr[1], ACK_CHECK_EN);  // address low byte
    // Send repeated start
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, device_addr_word1, ACK_CHECK_EN);
    for (int index = 0; index < (no_of_bytes_to_read - 1); index++)
    {
        i2c_master_read_byte(cmd, data_buff + index, I2C_MASTER_ACK);
    }
    i2c_master_read_byte(cmd, data_buff + (no_of_bytes_to_read - 1), I2C_MASTER_NACK);
    i2c_master_stop(cmd);
    esp_err_t ret = i2c_master_cmd_begin(0, cmd, 1000 / portTICK_RATE_MS);
    i2c_cmd_link_delete(cmd);

    return_I2c_lock(NULL);

    return ret;
}
