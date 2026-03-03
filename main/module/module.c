#include "module.h"
#include "http_parser_wrapper.h"
#include "module_definitions.h"
#include "rtc/rtc.h"
#include "lis3dh/lis3dh.h"
void module_start(void)
{
    http_parser_init_sub();
    lcd_init();
    buzzer_init();
#ifdef SOLID_LEDS
    led_init();
#endif
    rgb_led_init();
  //  hlw_init();
    rtc_task();
    rfid_init();
#ifdef LIS3DH  //* Not Enabled Accelerometer yet because it slows scanning speed
    Lis3dhInit();
#endif
#ifdef SEVEN_SEGMENTS
    seven_segment_init();
#endif
}