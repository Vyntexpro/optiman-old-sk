//* STD LIBRARY
#include <stdint.h>
#include <stdio.h>
#include <string.h>
//* Platform Library
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "driver/i2c.h"
#include "esp_log.h"

//* Applicaiton Library
#include "Ssd1306Constants.h"
#include "Ssd1306ProtocolHandler.h"
#include "constantstypos.h"


#define I2C_NUM I2C_NUM_0

#define I2C_MASTER_FREQ_HZ \
    400000 /*!< I2C clock of SSD1306 can run at 400 kHz max. */
uint8_t PlatformI2cSend(uint8_t *data, uint8_t lenght, uint8_t slaveAddr);
uint8_t PlatformI2cSend(uint8_t *data, uint8_t lenght, uint8_t slaveAddr)
{

    esp_err_t err = i2c_master_write_to_device(0, slaveAddr, data, lenght, 1000 / portTICK_RATE_MS);
    return err == ESP_OK ? 1 : 0;
}
void Ssd1306ProtocolHandlerMasterInit(SSD1306_t *dev, int16_t sda, int16_t scl, int16_t reset)
{
    i2c_config_t i2c_config = {
        .mode             = I2C_MODE_MASTER,
        .sda_io_num       = sda,
        .scl_io_num       = scl,
        .sda_pullup_en    = GPIO_PULLUP_ENABLE,
        .scl_pullup_en    = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_MASTER_FREQ_HZ};
    ESP_ERROR_CHECK(i2c_param_config(I2C_NUM, &i2c_config));
    ESP_ERROR_CHECK(i2c_driver_install(I2C_NUM, I2C_MODE_MASTER, 0, 0, 0));
    if (reset >= 0)
    {
        //gpio_pad_select_gpio(reset);
        gpio_reset_pin(reset);
        gpio_set_direction(reset, GPIO_MODE_OUTPUT);
        gpio_set_level(reset, 0);
        vTaskDelay(50 / portTICK_PERIOD_MS);
        gpio_set_level(reset, 1);
    }
    dev->_address = I2CAddress;
    dev->_flip    = false;
}

void Ssd1306ProtocolHandlerInit(SSD1306_t *dev, int width, int height)
{
    uint8_t buffer[50] = {0};
    uint8_t index      = 0;
    dev->_width        = width;
    dev->_height       = height;
    dev->_pages        = 8;
    if (dev->_height == 32)
        dev->_pages = 4;

    //PlatformI2cSetAddress(I2CAddress);

    buffer[index++] = OLED_CONTROL_BYTE_CMD_STREAM;
    buffer[index++] = OLED_CMD_DISPLAY_OFF;
    buffer[index++] = OLED_CMD_SET_MUX_RATIO;

    buffer[index++] = (dev->_height == 64) ? 0x3F : 0x1F;

    buffer[index++] = OLED_CMD_SET_DISPLAY_OFFSET;
    buffer[index++] = 0x00;
    buffer[index++] = OLED_CMD_SET_DISPLAY_START_LINE;
    buffer[index++] = SH1106_CMD_SET_LOWER_COLUMN; // Fix column addressing
    buffer[index++] = SH1106_CMD_SET_HIGHER_COLUMN;
    if (dev->_flip)
    {
        buffer[index++] = OLED_CMD_SET_SEGMENT_REMAP_0;
    }
    else
    {
        buffer[index++] = OLED_CMD_SET_SEGMENT_REMAP_1;
    }

    buffer[index++] = OLED_CMD_SET_COM_SCAN_MODE;
    buffer[index++] = OLED_CMD_SET_DISPLAY_CLK_DIV;
    buffer[index++] = 0x80;
    buffer[index++] = OLED_CMD_SET_COM_PIN_MAP;
    if (dev->_height == 64)
        buffer[index++] = 0x12;
    if (dev->_height == 32)
        buffer[index++] = 0x02;

    buffer[index++] = OLED_CMD_SET_CONTRAST;
    buffer[index++] = 0xFF;
    buffer[index++] = OLED_CMD_DISPLAY_RAM;
    buffer[index++] = OLED_CMD_SET_VCOMH_DESELCT;
    buffer[index++] = 0x40;
    buffer[index++] = OLED_CMD_SET_MEMORY_ADDR_MODE;
    buffer[index++] = 0x02;
    buffer[index++] = OLED_CMD_SET_PAGE_ADDR_MODE;


    buffer[index++] = 0x00;
    // Set Higher Column Start Address for Page Addressing Mode
    buffer[index++] = 0x10;
   // buffer[index++] = OLED_CMD_SET_CHARGE_PUMP;  // 8D
    buffer[index++] = 0xAD;
    buffer[index++] = 0x8B;
    buffer[index++] = OLED_CMD_DEACTIVE_SCROLL;  // 2E
    buffer[index++] = OLED_CMD_DISPLAY_NORMAL;   // A6
    buffer[index++] = OLED_CMD_DISPLAY_ON;       // AF

    PlatformI2cSend(buffer, index, I2CAddress);
    printf("OLED configured successfully");
}

void Ssd1306ProtocolHandlerDisplayImage(SSD1306_t *dev, int page, int seg, uint8_t *images, int width)
{
    uint8_t buffer[256] = {0};
    uint8_t index       = 0;
    if (page >= dev->_pages)
        return;
    if (seg >= dev->_width)
        return;

    // int _seg = seg + CONFIG_OFFSETX; // TODO :
    int _seg = seg + 0;

    uint8_t columLow  = _seg & 0x0F;
    uint8_t columHigh = (_seg >> 4) & 0x0F;

    int _page = page;
    if (dev->_flip)
    {
        _page = (dev->_pages - page) - 1;
    }

    //PlatformI2cSetAddress(dev->_address);

    buffer[index++] = OLED_CONTROL_BYTE_CMD_STREAM;
    // Set Lower Column Start Address for Page Addressing Mode
    buffer[index++] = (0x00 + columLow);
    // Set Higher Column Start Address for Page Addressing Mode
    buffer[index++] = (0x10 + columHigh);
    // Set Page Start Address for Page Addressing Mode
    buffer[index++] = 0xB0 | _page;
    PlatformI2cSend(buffer, index, I2CAddress);

    index           = 0;
    buffer[index++] = OLED_CONTROL_BYTE_DATA_STREAM;
    memcpy(&buffer[index], images, width);
    index = index + width;
    PlatformI2cSend(buffer, index, I2CAddress);
}

void Ssd1306ProtocolHandlerContrast(SSD1306_t *dev, int contrast)
{
    uint8_t index       = 0;
    uint8_t buffer[256] = {0};
    int _contrast       = contrast;
    if (contrast < 0x0)
        _contrast = 0;
    if (contrast > 0xFF)
        _contrast = 0xFF;

    //PlatformI2cSetAddress(dev->_address);
    buffer[index++] = OLED_CONTROL_BYTE_CMD_STREAM;
    buffer[index++] = OLED_CMD_SET_CONTRAST;
    buffer[index++] = _contrast;
    PlatformI2cSend(buffer, index, I2CAddress);
}

void Ssd1306ProtocolHandlerDisplayOnOff(SSD1306_t *dev, char *instruction)
{
    uint8_t index       = 0;
    uint8_t buffer[256] = {0};

    //PlatformI2cSetAddress(dev->_address);
    buffer[index++] = OLED_CONTROL_BYTE_CMD_STREAM;

    if (!strcmp(instruction, "On"))
        buffer[index++] = 0xAF;
    if (!strcmp(instruction, "Off"))
        buffer[index++] = 0xAE;

    PlatformI2cSend(buffer, index, I2CAddress);
}

void Ssd1306ProtocolHandlerHardwareScroll(SSD1306_t *dev, ssd1306_scroll_type_t scroll)
{
    uint8_t index       = 0;
    uint8_t buffer[256] = {0};

    // PlatformI2cStart();
    //PlatformI2cSetAddress(dev->_address);

    buffer[index++] = OLED_CONTROL_BYTE_CMD_STREAM;

    if (scroll == SCROLL_RIGHT)
    {
        buffer[index++] = OLED_CMD_HORIZONTAL_RIGHT;  // 26
        buffer[index++] = 0x00;                       // Dummy byte
        buffer[index++] = 0x00;                       // Define start page address
        buffer[index++] = 0x07;                       // Frame frequency
        buffer[index++] = 0x07;                       // Define end page address
        buffer[index++] = 0x00;                       //
        buffer[index++] = 0xFF;                       //
        buffer[index++] = OLED_CMD_ACTIVE_SCROLL;     // 2F
    }

    if (scroll == SCROLL_LEFT)
    {
        buffer[index++] = OLED_CMD_HORIZONTAL_LEFT;  // 27
        buffer[index++] = 0x00;                      // Dummy byte
        buffer[index++] = 0x00;                      // Define start page address
        buffer[index++] = 0x07;                      // Frame frequency
        buffer[index++] = 0x07;                      // Define end page address
        buffer[index++] = 0x00;                      //
        buffer[index++] = 0xFF;                      //
        buffer[index++] = OLED_CMD_ACTIVE_SCROLL;    // 2F
    }

    if (scroll == SCROLL_DOWN)
    {
        buffer[index++] = OLED_CMD_CONTINUOUS_SCROLL;  // 29
        buffer[index++] = 0x00;                        // Dummy byte
        buffer[index++] = 0x00;                        // Define start page address
        buffer[index++] = 0x07;                        // Frame frequency
        // buffer[index++] = 0x01; // Define end page address
        buffer[index++] = 0x00;  // Define end page address
        buffer[index++] = 0x3F;  // Vertical scrolling offset

        buffer[index++] = OLED_CMD_VERTICAL;  // A3
        buffer[index++] = 0x00;
        if (dev->_height == 64)
            // buffer[index++] = 0x7F;
            buffer[index++] = 0x40;
        if (dev->_height == 32)
            buffer[index++] = 0x20;
        buffer[index++] = OLED_CMD_ACTIVE_SCROLL;  // 2F
    }

    if (scroll == SCROLL_UP)
    {
        buffer[index++] = OLED_CMD_CONTINUOUS_SCROLL;  // 29
        buffer[index++] = 0x00;                        // Dummy byte
        buffer[index++] = 0x00;                        // Define start page address
        buffer[index++] = 0x07;                        // Frame frequency
        // buffer[index++] = 0x01; // Define end page address
        buffer[index++] = 0x00;  // Define end page address
        buffer[index++] = 0x01;  // Vertical scrolling offset

        buffer[index++] = OLED_CMD_VERTICAL;  // A3
        buffer[index++] = 0x00;
        if (dev->_height == 64)
            // buffer[index++] = 0x7F;
            buffer[index++] = 0x40;
        if (dev->_height == 32)
            buffer[index++] = 0x20;
        buffer[index++] = OLED_CMD_ACTIVE_SCROLL;  // 2F
    }

    if (scroll == SCROLL_STOP)
    {
        buffer[index++] = OLED_CMD_DEACTIVE_SCROLL;  // 2E
    }

    PlatformI2cSend(buffer, index, I2CAddress);
}
