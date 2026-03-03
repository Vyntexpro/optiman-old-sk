#ifndef ___PARSER_WRAPPER_H___
#define ___PARSER_WRAPPER_H___

#include "stdbool.h"
#include "stdint.h"
bool parse_http_data_response(char *response, char *payload, uint16_t *status_code, uint16_t size_of_buff);
void http_parser_init_sub(void);

#define RESPONSE_MAX_SIZE 1024 * 2

#endif
