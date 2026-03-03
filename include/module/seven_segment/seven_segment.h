#ifndef SEVEN_SEGMENT_H_
#define SEVEN_SEGMENT_H_


#define DELAY        1000
#define HOST         HSPI_HOST
#define PIN_NUM_MOSI 23
#define PIN_NUM_CLK  18
#define PIN_NUM_CS   5

void seven_segment_init(void);

#endif