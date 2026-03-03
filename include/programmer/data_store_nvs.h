#ifndef _DATA_STORE_NVS_H
#define _DATA_STORE_NVS_H
#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
/**
 * @brief Enumeration for data types used in EEPROM storage.
 */
typedef enum
{
    NVS_READ,
    NVS_WRITE,
} eNvsActionType_t;

typedef enum
{
    NVS_U8,
    NVS_U16,
    NVS_U32,
    NVS_STR
} eNvsParamType_t;
bool eeprom_read(const char *namespace_name, char *key, void *value, eNvsParamType_t type);
bool eeprom_write(const char *namespace_name, char *key, void *value, eNvsParamType_t type);

void NVS_init();

#endif  // _DATA_STORE_NVS_H