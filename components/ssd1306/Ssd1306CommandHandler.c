//* STD LIBRARY
#include "esp_log.h"
#include <string.h>
//* Applicaiton Library
#include "Ssd1306CommandHandler.h"
#include "Ssd1306ProtocolHandler.h"
#include "constantstypos.h"
#include "fontBasic.h"
//*FreeRTOD Library
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define TAG "SSD1306"

#define PACK8 __attribute__((aligned(__alignof__(uint8_t)), packed))

typedef union out_column_t
{
    uint32_t u32;
    uint8_t u8[4];
} PACK8 out_column_t;

/////////////////////////////////////////////////scaled text at postion///////////////////////////
void Ssd1306CommandHandlerDisplayTextScaledAtPosition(SSD1306_t *dev, int page, int start_column,
                                                      char *text, int text_len, bool invert, uint8_t scale)
{
    if (page >= dev->_pages || scale < 1)
        return;
    if (start_column < 0 || start_column >= 131)
        return;

    int char_width = 6 * scale;
    int _text_len = text_len;

    // Ensure text fits on screen width
    if (_text_len > (131 - start_column) / char_width)
        _text_len = (131 - start_column) / char_width;

    uint8_t seg = start_column;

    for (uint8_t nn = 0; nn < _text_len; nn++)
    {
        uint8_t const *const in_columns = font8x8_basic_tr[(uint8_t)text[nn]];

        // Create scaled character data
        out_column_t out_columns[8];
        memset(out_columns, 0, sizeof(out_columns));

        for (uint8_t xx = 0; xx < 8; xx++)
        {
            uint32_t in_bitmask = 0b1;
            uint32_t out_bitmask = (1 << scale) - 1;

            for (uint8_t yy = 0; yy < 8; yy++)
            {
                if (in_columns[xx] & in_bitmask)
                {
                    out_columns[xx].u32 |= out_bitmask;
                }
                in_bitmask <<= 1;
                out_bitmask <<= scale;
            }
        }

        // Render scaled character
        for (uint8_t yy = 0; yy < scale; yy++)
        {
            uint8_t image[8 * scale];
            for (uint8_t xx = 0; xx < 8; xx++)
            {
                for (uint8_t s = 0; s < scale; s++)
                {
                    image[xx * scale + s] = out_columns[xx].u8[yy];
                }
            }

            if (invert)
                Ssd1306CommandHandlerInvert(image, 8 * scale);
            if (dev->_flip)
                Ssd1306CommandHandlerFlip(image, 8 * scale);

            int target_page = page + yy;
            if (target_page < dev->_pages)
            {
                Ssd1306ProtocolHandlerDisplayImage(dev, target_page, seg, image, 8 * scale);
                memcpy(&dev->_page[target_page]._segs[seg], image, 8 * scale);
            }
        }

        seg += char_width; // move to next character position
    }
}

void Ssd1306CommandHandlerDisplayTextatPosition(SSD1306_t *dev, int page, int start_column, char *text, int text_len, bool invert)
{
    if (page >= dev->_pages)
        return;
    if (start_column < 0 || start_column >= 131)
        return;

    int _text_len = text_len;
    if (_text_len > (131 - start_column) / 6)
        _text_len = (131 - start_column) / 6; // prevent writing beyond screen width

    uint8_t seg = start_column; // start from the given column
    uint8_t image[6];

    for (uint8_t i = 0; i < _text_len; i++)
    {
        memcpy(image, font8x8_basic_tr[(uint8_t)text[i]], 6);
        if (invert)
            Ssd1306CommandHandlerInvert(image, 6);
        if (dev->_flip)
            Ssd1306CommandHandlerFlip(image, 6);
        Ssd1306CommandHandlerDisplayImage(dev, page, seg, image, 6);

        seg += 6; // move to the next character position (8 pixels per char)
    }
}


void Ssd1306CommandHandlerInit(SSD1306_t *dev, int width, int height)
{
    Ssd1306ProtocolHandlerInit(dev, width, height);

    // Initialize internal buffer
    for (int i = 0; i < dev->_pages; i++)
    {
        memset(dev->_page[i]._segs, 0, 131);
    }
}

int ssd1306GetWidth(SSD1306_t *dev)
{
    return dev->_width;
}

int ssd1306GetHeight(SSD1306_t *dev)
{
    return dev->_height;
}

int ssd1306GetPages(SSD1306_t *dev)
{
    return dev->_pages;
}

void Ssd1306CommandHandlerShowBuffer(SSD1306_t *dev)
{

    for (int page = 0; page < dev->_pages; page++)
    {
        Ssd1306ProtocolHandlerDisplayImage(dev, page, 0, dev->_page[page]._segs, dev->_width);
    }
}

void Ssd1306CommandHandlerSetBuffer(SSD1306_t *dev, uint8_t *buffer)
{
    int index = 0;
    for (int page = 0; page < dev->_pages; page++)
    {
        memcpy(&dev->_page[page]._segs, &buffer[index], 131);
        index = index + 131;
    }
}

void Ssd1306CommandHandlerGetBuffer(SSD1306_t *dev, uint8_t *buffer)
{
    int index = 0;
    for (int page = 0; page < dev->_pages; page++)
    {
        memcpy(&buffer[index], &dev->_page[page]._segs, 131);
        index = index + 131;
    }
}

void Ssd1306CommandHandlerDisplayImage(SSD1306_t *dev, int page, int seg, uint8_t *images,
                                       int width)
{
    Ssd1306ProtocolHandlerDisplayImage(dev, page, seg+2, images, width);

    // Set to internal buffer
    memcpy(&dev->_page[page]._segs[seg+2], images, width);
}

void Ssd1306CommandHandlerDisplayText(SSD1306_t *dev, int page, char *text, int text_len,
                                      bool invert)
{
    if (page >= dev->_pages)
        return;
    int _text_len = text_len;
    if (_text_len > 16)
        _text_len = 16;

    uint8_t seg = 0;
    uint8_t image[8];
    for (uint8_t i = 0; i < _text_len; i++)
    {
        memcpy(image, font8x8_basic_tr[(uint8_t)text[i]], 8);
        if (invert)
            Ssd1306CommandHandlerInvert(image, 8);
        if (dev->_flip)
            Ssd1306CommandHandlerFlip(image, 8);
        Ssd1306CommandHandlerDisplayImage(dev, page, seg, image, 8);
#if 0
		if (dev->_address == SPIAddress) {
			spi_display_image(dev, page, seg, image, 8);
		} else {
			Ssd1306ProtocolHandlerDisplayImage(dev, page, seg, image, 8);
		}
#endif
        seg = seg + 8;
    }
}

// by Coert Vonk
void Ssd1306CommandHandlerDisplayTextX3(SSD1306_t *dev, int page, char *text, int text_len,
                                        bool invert)
{
    if (page >= dev->_pages)
        return;
    int _text_len = text_len;
    if (_text_len > 5)
        _text_len = 5;

    uint8_t seg = 0;

    for (uint8_t nn = 0; nn < _text_len; nn++)
    {

        uint8_t const *const in_columns = font8x8_basic_tr[(uint8_t)text[nn]];

        // make the character 3x as high
        out_column_t out_columns[8];
        memset(out_columns, 0, sizeof(out_columns));

        for (uint8_t xx = 0; xx < 8; xx++)
        {  // for each column (x-direction)

            uint32_t in_bitmask  = 0b1;
            uint32_t out_bitmask = 0b111;

            for (uint8_t yy = 0; yy < 8; yy++)
            {  // for pixel (y-direction)
                if (in_columns[xx] & in_bitmask)
                {
                    out_columns[xx].u32 |= out_bitmask;
                }
                in_bitmask <<= 1;
                out_bitmask <<= 3;
            }
        }

        // render character in 8 column high pieces, making them 3x as wide
        for (uint8_t yy = 0; yy < 3;
             yy++)
        {  // for each group of 8 pixels high (y-direction)

            uint8_t image[24];
            for (uint8_t xx = 0; xx < 8; xx++)
            {  // for each column (x-direction)
                image[xx * 3 + 0] = image[xx * 3 + 1] = image[xx * 3 + 2] =
                    out_columns[xx].u8[yy];
            }
            if (invert)
                Ssd1306CommandHandlerInvert(image, 24);
            if (dev->_flip)
                Ssd1306CommandHandlerFlip(image, 24);

            Ssd1306ProtocolHandlerDisplayImage(dev, page + yy, seg, image, 24);

            memcpy(&dev->_page[page + yy]._segs[seg], image, 24);
        }
        seg = seg + 24;
    }
}
void Ssd1306CommandHandlerDisplayTextScaled(SSD1306_t *dev, int page, char *text, int text_len, 
                                            bool invert, uint8_t scale)
{
    if (page >= dev->_pages || scale < 1) return;

    int _text_len = text_len;
    int char_width = 7 * scale;  // Adjust width based on scale
    int char_height = 7 * scale; // Adjust height based on scale

    if (_text_len > (131 / char_width)) // Limit text to fit the screen width
        _text_len = 131 / char_width;

    uint8_t seg = 0;

    for (uint8_t nn = 0; nn < _text_len; nn++)
    {
        uint8_t const *const in_columns = font8x8_basic_tr[(uint8_t)text[nn]];

        // Make the character 'scale' times larger
        out_column_t out_columns[8];
        memset(out_columns, 0, sizeof(out_columns));

        for (uint8_t xx = 0; xx < 7; xx++)
        {  
            uint32_t in_bitmask  = 0b1;
            uint32_t out_bitmask = (1 << scale) - 1;  // e.g., scale=2 → 0b11, scale=3 → 0b111

            for (uint8_t yy = 0; yy < 7; yy++)
            {  
                if (in_columns[xx] & in_bitmask)
                {
                    out_columns[xx].u32 |= out_bitmask;
                }
                in_bitmask <<= 1;
                out_bitmask <<= scale;  
            }
        }

        // Render character in 8-column-high pieces, making them 'scale' times as wide
        for (uint8_t yy = 0; yy < scale; yy++)  
        {
            uint8_t image[8 * scale];  // Dynamic width allocation
            for (uint8_t xx = 0; xx < 8; xx++)
            {
                for (uint8_t s = 0; s < scale; s++)  // Duplicate columns 'scale' times
                {
                    image[xx * scale + s] = out_columns[xx].u8[yy];
                }
            }
            if (invert)
                Ssd1306CommandHandlerInvert(image, 7 * scale);
            if (dev->_flip)
                Ssd1306CommandHandlerFlip(image, 7 * scale);

            Ssd1306ProtocolHandlerDisplayImage(dev, page + yy, seg, image, 7 * scale);

            memcpy(&dev->_page[page + yy]._segs[seg], image, 7 * scale);
        }
        seg += 6 * scale;  
    }
}

void Ssd1306CommandHandlerClearScreen(SSD1306_t *dev, bool invert)
{
    char space[19];
    memset(space, 0x00, sizeof(space));
    for (int page = 0; page < dev->_pages; page++)
    {
        printf("%i \n", page);
        Ssd1306CommandHandlerDisplayText(dev, page, space, sizeof(space), invert);
    }
}

void Ssd1306CommandHandlerClearLine(SSD1306_t *dev, int page, bool invert)
{
    char space[20];
    memset(space, 0x00, sizeof(space));
    Ssd1306CommandHandlerDisplayText(dev, page, space, sizeof(space), invert);
}

void Ssd1306CommandHandlerContrast(SSD1306_t *dev, int contrast)
{
    Ssd1306ProtocolHandlerContrast(dev, contrast);
}

void Ssd1306CommandHandlerSwitchDisplay(SSD1306_t *dev, char *OnOff)
{
    Ssd1306ProtocolHandlerDisplayOnOff(dev, OnOff);
}

void Ssd1306CommandHandlerSoftwareScroll(SSD1306_t *dev, int start, int end)
{
    // // printf("software_scroll start=%d end=%d _pages=%d", start, end,
    //          dev->_pages);
    if (start < 0 || end < 0)
    {
        dev->_scEnable = false;
    }
    else if (start >= dev->_pages || end >= dev->_pages)
    {
        dev->_scEnable = false;
    }
    else
    {
        dev->_scEnable    = true;
        dev->_scStart     = start;
        dev->_scEnd       = end;
        dev->_scDirection = 1;
        if (start > end)
            dev->_scDirection = -1;
    }
}

void Ssd1306CommandHandlerScrollText(SSD1306_t *dev, char *text, int text_len,
                                     bool invert)
{
    // // printf("dev->_scEnable=%d", dev->_scEnable);
    if (dev->_scEnable == false)
        return;

    void (*func)(SSD1306_t * dev, int page, int seg, uint8_t *images, int width);

    func = Ssd1306ProtocolHandlerDisplayImage;

    int srcIndex = dev->_scEnd - dev->_scDirection;
    while (1)
    {
        int dstIndex = srcIndex + dev->_scDirection;
        // // printf("srcIndex=%d dstIndex=%d", srcIndex, dstIndex);
        for (int seg = 0; seg < dev->_width; seg++)
        {
            dev->_page[dstIndex]._segs[seg] = dev->_page[srcIndex]._segs[seg];
        }
        (*func)(dev, dstIndex, 0, dev->_page[dstIndex]._segs,
                sizeof(dev->_page[dstIndex]._segs));
        if (srcIndex == dev->_scStart)
            break;
        srcIndex = srcIndex - dev->_scDirection;
    }

    int _text_len = text_len;
    if (_text_len > 16)
        _text_len = 16;

    Ssd1306CommandHandlerDisplayText(dev, srcIndex, text, text_len, invert);
}

void Ssd1306CommandHandlerScrollClear(SSD1306_t *dev)
{
    // // printf("dev->_scEnable=%d", dev->_scEnable);
    if (dev->_scEnable == false)
        return;

    int srcIndex = dev->_scEnd - dev->_scDirection;
    while (1)
    {
        int dstIndex = srcIndex + dev->_scDirection;
        // // printf("srcIndex=%d dstIndex=%d", srcIndex, dstIndex);
        Ssd1306CommandHandlerClearLine(dev, dstIndex, false);
        if (dstIndex == dev->_scStart)
            break;
        srcIndex = srcIndex - dev->_scDirection;
    }
}

void Ssd1306CommandHandlerHardwareScroll(SSD1306_t *dev, ssd1306_scroll_type_t scroll)
{
    Ssd1306ProtocolHandlerHardwareScroll(dev, scroll);
}

// delay = 0 : display with no wait
// delay > 0 : display with wait
// delay < 0 : no display
void Ssd1306CommandHandlerWrapArround(SSD1306_t *dev, ssd1306_scroll_type_t scroll,
                                      int start, int end, int8_t delay)
{
    if (scroll == SCROLL_RIGHT)
    {
        int _start = start;  // 0 to 7
        int _end   = end;    // 0 to 7
        if (_end >= dev->_pages)
            _end = dev->_pages - 1;
        uint8_t wk;
        // for (int page=0;page<dev->_pages;page++) {
        for (int page = _start; page <= _end; page++)
        {
            wk = dev->_page[page]._segs[131];
            for (int seg = 131; seg > 0; seg--)
            {
                dev->_page[page]._segs[seg] = dev->_page[page]._segs[seg - 1];
            }
            dev->_page[page]._segs[0] = wk;
        }
    }
    else if (scroll == SCROLL_LEFT)
    {
        int _start = start;  // 0 to 7
        int _end   = end;    // 0 to 7
        if (_end >= dev->_pages)
            _end = dev->_pages - 1;
        uint8_t wk;
        // for (int page=0;page<dev->_pages;page++) {
        for (int page = _start; page <= _end; page++)
        {
            wk = dev->_page[page]._segs[0];
            for (int seg = 0; seg < 131; seg++)
            {
                dev->_page[page]._segs[seg] = dev->_page[page]._segs[seg + 1];
            }
            dev->_page[page]._segs[131] = wk;
        }
    }
    else if (scroll == SCROLL_UP)
    {
        int _start = start;  // 0 to {width-1}
        int _end   = end;    // 0 to {width-1}
        if (_end >= dev->_width)
            _end = dev->_width - 1;
        uint8_t wk0;
        uint8_t wk1;
        uint8_t wk2;
        uint8_t save[132];
        // Save pages 0
        for (int seg = 0; seg < 131; seg++)
        {
            save[seg] = dev->_page[0]._segs[seg];
        }
        // Page0 to Page6
        for (int page = 0; page < dev->_pages - 1; page++)
        {
            // for (int seg=0;seg<131;seg++) {
            for (int seg = _start; seg <= _end; seg++)
            {
                wk0 = dev->_page[page]._segs[seg];
                wk1 = dev->_page[page + 1]._segs[seg];
                if (dev->_flip)
                    wk0 = Ssd1306CommandHandlerRotateByte(wk0);
                if (dev->_flip)
                    wk1 = Ssd1306CommandHandlerRotateByte(wk1);
                if (seg == 0)
                {
                    // // printf("b page=%d wk0=%02x wk1=%02x", page, wk0, wk1);
                }
                wk0 = wk0 >> 1;
                wk1 = wk1 & 0x01;
                wk1 = wk1 << 7;
                wk2 = wk0 | wk1;
                if (seg == 0)
                {
                    // // printf("a page=%d wk0=%02x wk1=%02x wk2=%02x", page, wk0, wk1, wk2);
                }
                if (dev->_flip)
                    wk2 = Ssd1306CommandHandlerRotateByte(wk2);
                dev->_page[page]._segs[seg] = wk2;
            }
        }
        // Page7
        int pages = dev->_pages - 1;
        // for (int seg=0;seg<132;seg++) {
        for (int seg = _start; seg <= _end; seg++)
        {
            wk0 = dev->_page[pages]._segs[seg];
            wk1 = save[seg];
            if (dev->_flip)
                wk0 = Ssd1306CommandHandlerRotateByte(wk0);
            if (dev->_flip)
                wk1 = Ssd1306CommandHandlerRotateByte(wk1);
            wk0 = wk0 >> 1;
            wk1 = wk1 & 0x01;
            wk1 = wk1 << 7;
            wk2 = wk0 | wk1;
            if (dev->_flip)
                wk2 = Ssd1306CommandHandlerRotateByte(wk2);
            dev->_page[pages]._segs[seg] = wk2;
        }
    }
    else if (scroll == SCROLL_DOWN)
    {
        int _start = start;  // 0 to {width-1}
        int _end   = end;    // 0 to {width-1}
        if (_end >= dev->_width)
            _end = dev->_width - 1;
        uint8_t wk0;
        uint8_t wk1;
        uint8_t wk2;
        uint8_t save[132];
        // Save pages 7
        int pages = dev->_pages - 1;
        for (int seg = 0; seg < 131; seg++)
        {
            save[seg] = dev->_page[pages]._segs[seg];
        }
        // Page7 to Page1
        for (int page = pages; page > 0; page--)
        {
            // for (int seg=0;seg<132;seg++) {
            for (int seg = _start; seg <= _end; seg++)
            {
                wk0 = dev->_page[page]._segs[seg];
                wk1 = dev->_page[page - 1]._segs[seg];
                if (dev->_flip)
                    wk0 = Ssd1306CommandHandlerRotateByte(wk0);
                if (dev->_flip)
                    wk1 = Ssd1306CommandHandlerRotateByte(wk1);
                if (seg == 0)
                {
                    // // printf("b page=%d wk0=%02x wk1=%02x", page, wk0, wk1);
                }
                wk0 = wk0 << 1;
                wk1 = wk1 & 0x80;
                wk1 = wk1 >> 7;
                wk2 = wk0 | wk1;
                if (seg == 0)
                {
                    // // printf("a page=%d wk0=%02x wk1=%02x wk2=%02x", page, wk0, wk1, wk2);
                }
                if (dev->_flip)
                    wk2 = Ssd1306CommandHandlerRotateByte(wk2);
                dev->_page[page]._segs[seg] = wk2;
            }
        }
        // Page0
        // for (int seg=0;seg<132;seg++) {
        for (int seg = _start; seg <= _end; seg++)
        {
            wk0 = dev->_page[0]._segs[seg];
            wk1 = save[seg];
            if (dev->_flip)
                wk0 = Ssd1306CommandHandlerRotateByte(wk0);
            if (dev->_flip)
                wk1 = Ssd1306CommandHandlerRotateByte(wk1);
            wk0 = wk0 << 1;
            wk1 = wk1 & 0x80;
            wk1 = wk1 >> 7;
            wk2 = wk0 | wk1;
            if (dev->_flip)
                wk2 = Ssd1306CommandHandlerRotateByte(wk2);
            dev->_page[0]._segs[seg] = wk2;
        }
    }

    if (delay >= 0)
    {
        for (int page = 0; page < dev->_pages; page++)
        {
            Ssd1306ProtocolHandlerDisplayImage(dev, page, 0, dev->_page[page]._segs, 132);
            if (delay)
                vTaskDelay(delay);
        }
    }
}

void Ssd1306CommandHandlerBitmaps(SSD1306_t *dev, int xpos, int ypos, uint8_t *bitmap,
                                  int width, int height, bool invert)
{
    if ((width % 8) != 0)
    {
        // // ESP_LOGE(TAG, "width must be a multiple of 8");
        return;
    }
    int _width = width / 8;
    uint8_t wk0;
    uint8_t wk1;
    uint8_t wk2;
    uint8_t page    = (ypos / 8);
    uint8_t _seg    = xpos;
    uint8_t dstBits = (ypos % 8);
    // printf("ypos=%d page=%d dstBits=%d", ypos, page, dstBits);
    int offset = 0;
    for (int _height = 0; _height < height; _height++)
    {
        for (int index = 0; index < _width; index++)
        {
            for (int srcBits = 7; srcBits >= 0; srcBits--)
            {
                wk0 = dev->_page[page]._segs[_seg];
                if (dev->_flip)
                    wk0 = Ssd1306CommandHandlerRotateByte(wk0);

                wk1 = bitmap[index + offset];
                if (invert)
                    wk1 = ~wk1;

                // wk2 = Ssd1306CommandHandlerCopyBit(bitmap[index+offset], srcBits, wk0, dstBits);
                wk2 = Ssd1306CommandHandlerCopyBit(wk1, srcBits, wk0, dstBits);
                if (dev->_flip)
                    wk2 = Ssd1306CommandHandlerRotateByte(wk2);

                // printf("index=%d offset=%d page=%d _seg=%d, wk2=%02x", index, offset, page, _seg, wk2);
                dev->_page[page]._segs[_seg] = wk2;
                _seg++;
            }
        }
        vTaskDelay(1);
        offset = offset + _width;
        dstBits++;
        _seg = xpos;
        if (dstBits == 8)
        {
            page++;
            dstBits = 0;
        }
    }

#if 0
	for (int _seg=ypos;_seg<ypos+width;_seg++) {
		ssd1306_dump_page(dev, page-1, _seg);
	}
	for (int _seg=ypos;_seg<ypos+width;_seg++) {
		ssd1306_dump_page(dev, page, _seg);
	}
#endif
    Ssd1306CommandHandlerShowBuffer(dev);
}

// Set pixel to internal buffer. Not show it.
void _Ssd1306CommandHandler_pixel(SSD1306_t *dev, int xpos, int ypos, bool invert)
{
    uint8_t _page = (ypos / 8);
    uint8_t _bits = (ypos % 8);
    uint8_t _seg  = xpos;
    uint8_t wk0   = dev->_page[_page]._segs[_seg];
    uint8_t wk1   = 1 << _bits;
    // printf("ypos=%d _page=%d _bits=%d wk0=0x%02x wk1=0x%02x", ypos, _page, _bits, wk0, wk1);
    if (invert)
    {
        wk0 = wk0 & ~wk1;
    }
    else
    {
        wk0 = wk0 | wk1;
    }
    if (dev->_flip)
        wk0 = Ssd1306CommandHandlerRotateByte(wk0);
    // printf("wk0=0x%02x wk1=0x%02x", wk0, wk1);
    dev->_page[_page]._segs[_seg] = wk0;
}

// Set line to internal buffer. Not show it.
void _ssd1306_line(SSD1306_t *dev, int x1, int y1, int x2, int y2,
                   bool invert)
{
    int i;
    int dx, dy;
    int sx, sy;
    int E;

    /* distance between two points */
    dx = (x2 > x1) ? x2 - x1 : x1 - x2;
    dy = (y2 > y1) ? y2 - y1 : y1 - y2;

    /* direction of two point */
    sx = (x2 > x1) ? 1 : -1;
    sy = (y2 > y1) ? 1 : -1;

    /* inclination < 1 */
    if (dx > dy)
    {
        E = -dx;
        for (i = 0; i <= dx; i++)
        {
            _Ssd1306CommandHandler_pixel(dev, x1, y1, invert);
            x1 += sx;
            E += 2 * dy;
            if (E >= 0)
            {
                y1 += sy;
                E -= 2 * dx;
            }
        }

        /* inclination >= 1 */
    }
    else
    {
        E = -dy;
        for (i = 0; i <= dy; i++)
        {
            _Ssd1306CommandHandler_pixel(dev, x1, y1, invert);
            y1 += sy;
            E += 2 * dx;
            if (E >= 0)
            {
                x1 += sx;
                E -= 2 * dy;
            }
        }
    }
}

void Ssd1306CommandHandlerInvert(uint8_t *buf, size_t blen)
{
    uint8_t wk;
    for (int i = 0; i < blen; i++)
    {
        wk     = buf[i];
        buf[i] = ~wk;
    }
}

// Flip upside down
void Ssd1306CommandHandlerFlip(uint8_t *buf, size_t blen)
{
    for (int i = 0; i < blen; i++)
    {
        buf[i] = Ssd1306CommandHandlerRotateByte(buf[i]);
    }
}

uint8_t Ssd1306CommandHandlerCopyBit(uint8_t src, int srcBits, uint8_t dst, int dstBits)
{
    // printf("src=%02x srcBits=%d dst=%02x dstBits=%d", src, srcBits, dst, dstBits);
    uint8_t smask = 0x01 << srcBits;
    uint8_t dmask = 0x01 << dstBits;
    uint8_t _src  = src & smask;
#if 0
	if (_src != 0) _src = 1;
	uint8_t _wk = _src << dstBits;
	uint8_t _dst = dst | _wk;
#endif
    uint8_t _dst;
    if (_src != 0)
    {
        _dst = dst | dmask;  // set bit
    }
    else
    {
        _dst = dst & ~(dmask);  // clear bit
    }
    return _dst;
}

// Rotate 8-bit data
// 0x12-->0x48
uint8_t Ssd1306CommandHandlerRotateByte(uint8_t ch1)
{
    uint8_t ch2 = 0;
    for (int j = 0; j < 8; j++)
    {
        ch2 = (ch2 << 1) + (ch1 & 0x01);
        ch1 = ch1 >> 1;
    }
    return ch2;
}

void Ssd1306CommandHandlerFadeout(SSD1306_t *dev)
{
    void (*func)(SSD1306_t * dev, int page, int seg, uint8_t *images, int width);

    func = Ssd1306ProtocolHandlerDisplayImage;

    uint8_t image[1];
    for (int page = 0; page < dev->_pages; page++)
    {
        image[0] = 0xFF;
        for (int line = 0; line < 8; line++)
        {
            if (dev->_flip)
            {
                image[0] = image[0] >> 1;
            }
            else
            {
                image[0] = image[0] << 1;
            }
            for (int seg = 0; seg < 131; seg++)
            {
                (*func)(dev, page, seg, image, 1);
                dev->_page[page]._segs[seg] = image[0];
            }
        }
    }
}

void Ssd1306CommandHandlerDump(SSD1306_t dev)
{
    printf("_address=%x\n", dev._address);
    printf("_width=%x\n", dev._width);
    printf("_height=%x\n", dev._height);
    printf("_pages=%x\n", dev._pages);
}

void Ssd1306CommandHandlerDumpPage(SSD1306_t *dev, int page, int seg)
{
    // printf("dev->_page[%d]._segs[%d]=%02x", page, seg, dev->_page[page]._segs[seg]);
}

void Ssd1306CommandHandlerDrawBox(SSD1306_t *dev, int x, int y, int width, int height, bool invert) {
    int x2 = x + width - 1;  // Calculate bottom-right x coordinate
    int y2 = y + height - 1; // Calculate bottom-right y coordinate

    // Draw the four sides of the rectangle
    _ssd1306_line(dev, x, y, x2, y, invert);  // Top
    _ssd1306_line(dev, x, y2, x2, y2, invert); // Bottom
    _ssd1306_line(dev, x, y, x, y2, invert);  // Left
   _ssd1306_line(dev, x2, y, x2, y2, invert); // Right

    // Refresh the display to show the box
    Ssd1306CommandHandlerShowBuffer(dev);
}

void Ssd1306CommandHandlerDrawLine(SSD1306_t *dev, int x1, int y1, int x2, int y2, bool invert) {
    _ssd1306_line(dev, x1, y1, x2, y2, invert);  // Draw the line
    Ssd1306CommandHandlerShowBuffer(dev);  // Refresh the display
}
void Ssd1306CommandHandlerFillBox(SSD1306_t *dev,
                                 int x, int y,
                                 int width, int height,
                                 bool invert)
{
    int x2 = x + width - 1;
    int y2 = y + height - 1;

    for (int yy = y; yy <= y2; yy++)
    {
        _ssd1306_line(dev, x, yy, x2, yy, invert);
    }

    Ssd1306CommandHandlerShowBuffer(dev);
}
