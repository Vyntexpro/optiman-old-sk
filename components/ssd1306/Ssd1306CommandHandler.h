#ifndef SSD1306COMMANDHANDLER_H
#define SSD1306COMMANDHANDLER_H
//* STD LIBRARY
#include <stdint.h>
#include <stdio.h>
//* Applicaiton Library
#include "Ssd1306ProtocolHandler.h"
#include "constantstypos.h"

void Ssd1306CommandHandlerDisplayTextatPosition(SSD1306_t *dev, int page, int start_column, char *text, int text_len, bool invert);
void Ssd1306CommandHandlerInit(SSD1306_t *dev, int width, int height);
void Ssd1306CommandHandlerShowBuffer(SSD1306_t *dev);
void Ssd1306CommandHandlerSetBuffer(SSD1306_t *dev, uint8_t *buffer);
void Ssd1306CommandHandlerGetBuffer(SSD1306_t *dev, uint8_t *buffer);
void Ssd1306CommandHandlerDisplayImage(SSD1306_t *dev, int page, int seg, uint8_t *images, int width);
void Ssd1306CommandHandlerDisplayText(SSD1306_t *dev, int page, char *text, int text_len, bool invert);
void Ssd1306CommandHandlerDisplayTextX3(SSD1306_t *dev, int page, char *text, int text_len, bool invert);
void Ssd1306CommandHandlerDisplayTextScaled(SSD1306_t *dev, int page, char *text, int text_len, bool invert, uint8_t scale);
void Ssd1306CommandHandlerClearScreen(SSD1306_t *dev, bool invert);
void Ssd1306CommandHandlerClearLine(SSD1306_t *dev, int page, bool invert);
void Ssd1306CommandHandlerContrast(SSD1306_t *dev, int contrast);
void Ssd1306CommandHandlerSoftwareScroll(SSD1306_t *dev, int start, int end);
void Ssd1306CommandHandlerScrollText(SSD1306_t *dev, char *text, int text_len, bool invert);
void Ssd1306CommandHandlerScrollClear(SSD1306_t *dev);
void Ssd1306CommandHandlerHardwareScroll(SSD1306_t *dev, ssd1306_scroll_type_t scroll);
void Ssd1306CommandHandlerWrapArround(SSD1306_t *dev, ssd1306_scroll_type_t scroll, int start, int end, int8_t delay);
void Ssd1306CommandHandlerBitmaps(SSD1306_t *dev, int xpos, int ypos, uint8_t *bitmap, int width, int height, bool invert);
void _Ssd1306CommandHandler_pixel(SSD1306_t *dev, int xpos, int ypos, bool invert);
void _Ssd1306CommandHandler_line(SSD1306_t *dev, int x1, int y1, int x2, int y2, bool invert);
void Ssd1306CommandHandlerInvert(uint8_t *buf, size_t blen);
void Ssd1306CommandHandlerFlip(uint8_t *buf, size_t blen);
void Ssd1306CommandHandlerFadeout(SSD1306_t *dev);
void Ssd1306CommandHandlerDump(SSD1306_t dev);
void Ssd1306CommandHandlerDumpPage(SSD1306_t *dev, int page, int seg);
void Ssd1306CommandHandlerSwitchDisplay(SSD1306_t *dev, char *OnOff);
int Ssd1306CommandHandlerGetWidth(SSD1306_t *dev);
int Ssd1306CommandHandlerGetHeight(SSD1306_t *dev);
int Ssd1306CommandHandlerGetPages(SSD1306_t *dev);
uint8_t Ssd1306CommandHandlerCopyBit(uint8_t src, int srcBits, uint8_t dst, int dstBits);
uint8_t Ssd1306CommandHandlerRotateByte(uint8_t ch1);
void Ssd1306CommandHandlerDrawBox(SSD1306_t *dev, int x, int y, int width, int height, bool invert);
void Ssd1306CommandHandlerDrawLine(SSD1306_t *dev, int x1, int y1, int x2, int y2, bool invert);
void Ssd1306CommandHandlerDisplayTextScaledAtPosition(SSD1306_t *dev, int page, int start_column, char *text, int text_len, bool invert, uint8_t scale);
void Ssd1306CommandHandlerFillBox(SSD1306_t *dev,int x, int y,int width, int height,bool invert);

#endif  // SSD1306COMMANDHANDLER_H