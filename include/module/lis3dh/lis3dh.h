#ifndef LIS3DH_H_
#define LIS3DH_H_

#include <stdbool.h>
#include <stdint.h>
typedef struct
{
    int16_t temperatureRaw;
    int16_t dataRawAcceleration[3];
    float accelerationMg[3];
    float accelerationMpss[3];
    float getValue[4];
} Lis3dh_t;
void Lis3dhGetTemperature(float *temp);
void Lis3dhGetLis3dxyzAxisAcceleration(float *getReading);
void Lis3dhInit(void);

#endif  // LIS3DH_H_