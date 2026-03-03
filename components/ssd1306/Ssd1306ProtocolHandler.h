#ifndef SSD1306PROTOCOLHANDLER_H
#define SSD1306PROTOCOLHANDLER_H
//* STD LIBRARY
#include "constantstypos.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct
{
    bool _valid;  // Not using it anymore
    int _segLen;  // Not using it anymore
    uint8_t _segs[132];
} PAGE_t;

typedef struct
{
    int _address;
    int _width;
    int _height;
    int _pages;
    int _dc;
    bool _scEnable;
    int _scStart;
    int _scEnd;
    int _scDirection;
    PAGE_t _page[8];
    bool _flip;
} SSD1306_t;
SSD1306_t dev;

void Ssd1306ProtocolHandlerMasterInit(SSD1306_t *dev, int16_t sda, int16_t scl, int16_t reset);
void Ssd1306ProtocolHandlerInit(SSD1306_t *dev, int width, int height);
void Ssd1306ProtocolHandlerDisplayImage(SSD1306_t *dev, int page, int seg, uint8_t *images, int width);
void Ssd1306ProtocolHandlerContrast(SSD1306_t *dev, int contrast);
void Ssd1306ProtocolHandlerHardwareScroll(SSD1306_t *dev, ssd1306_scroll_type_t scroll);
void Ssd1306ProtocolHandlerDisplayOnOff(SSD1306_t *dev, char *instruction);

#endif  // SSD1306PROTOCOLHANDLER_H