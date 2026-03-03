#include "seven_segment/seven_segment.h"
#include "main.h"
#include "seven_segment/max7219.h"
#include "seven_segment/seven_segment_bts.h"
#include "tcp/tcp_definitions.h"
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

// #define ENABLE_SEVEN_SEG
#ifdef ENABLE_SEVEN_SEG

#define CHECK(expr, msg)                    \
    while ((res = expr) != ESP_OK)          \
    {                                       \
        printf(msg "\n", res);              \
        vTaskDelay(250 / portTICK_RATE_MS); \
    }

device_data_t device_data;

void seven_segment_task(void *pvParameter)
{
    esp_err_t res;

    // Configure SPI bus
    spi_bus_config_t cfg = {
        .mosi_io_num     = PIN_NUM_MOSI,
        .miso_io_num     = -1,
        .sclk_io_num     = PIN_NUM_CLK,
        .quadwp_io_num   = -1,
        .quadhd_io_num   = -1,
        .max_transfer_sz = 0,
        .flags           = 0};

    // Configure device
    max7219_t dev = {
        .cascade_size = 1,
        .digits       = 4,
        .mirrored     = false};

    CHECK(spi_bus_initialize(HOST, &cfg, 1),
          "Could not initialize SPI bus: %d");
    CHECK(max7219_init_desc(&dev, HOST, PIN_NUM_CS),
          "Could not initialize MAX7129 descriptor: %d");
    CHECK(max7219_init(&dev),
          "Could not initialize MAX7129: %d");

    char buf[10];
    while (1)
    {
        max7219_clear(&dev);
        if (device_data.is_socket_connected == false)
        {
            sprintf(buf, "%s", "St04");
            max7219_draw_text_7seg(&dev, 0, buf);
            vTaskDelay((DELAY / 3) / portTICK_PERIOD_MS);

            sprintf(buf, "%s", "S.t04");
            max7219_draw_text_7seg(&dev, 0, buf);
            vTaskDelay((DELAY / 3) / portTICK_PERIOD_MS);

            sprintf(buf, "%s", "S.t.04");
            max7219_draw_text_7seg(&dev, 0, buf);
            vTaskDelay((DELAY / 3) / portTICK_PERIOD_MS);

            sprintf(buf, "%s", "S.t.0.4");
            max7219_draw_text_7seg(&dev, 0, buf);
            vTaskDelay((DELAY / 3) / portTICK_PERIOD_MS);

            sprintf(buf, "%s", "S.t.0.4.");
            max7219_draw_text_7seg(&dev, 0, buf);
            vTaskDelay((DELAY / 3) / portTICK_PERIOD_MS);

            sprintf(buf, "%s", "S.t.0.4.");
            continue;
        }

        else if (device_data.login_status != LOGIN_STATUS && device_data.process_status != ANY_PROCESS)
            sprintf(buf, "%s", "St03");

        else if (device_data.login_status != LOGIN_STATUS)
            sprintf(buf, "%s", "St01");

        else if (device_data.process_status != ANY_PROCESS)
            sprintf(buf, "%s", "St02");

        else
            sprintf(buf, "%4u", device_data.counter);

        max7219_draw_text_7seg(&dev, 0, buf);
        vTaskDelay((DELAY) / portTICK_PERIOD_MS);
    }
}

void seven_segment_init()
{
    xTaskCreatePinnedToCore(seven_segment_task, "Seven Segment Task", configMINIMAL_STACK_SIZE * 4,
                            NULL, CONFIG_TASK_DEFAULT_PRIORITY, NULL, 1);
}


#endif