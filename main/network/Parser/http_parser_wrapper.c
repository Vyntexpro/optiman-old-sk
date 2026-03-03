#include "http_parser_wrapper.h"
#include "http_parser.h"
#include "stdbool.h"
#include "stdlib.h"
#include "string.h"

int body_cb(http_parser *parse, const char *at, size_t length);

http_parser *parser;
char *payload_ptr;
uint16_t user_buffer_size = 0;

http_parser_settings settings = {
    .on_message_begin    = NULL,
    .on_header_field     = NULL,
    .on_header_value     = NULL,
    .on_url              = NULL,
    .on_body             = body_cb,
    .on_headers_complete = NULL,
    .on_message_complete = NULL};

/**
 * @brief
 *
 * @param parse
 * @param at
 * @param length
 * @return int
 */
int body_cb(http_parser *parse, const char *at, size_t length)
{
    memset(payload_ptr, 0x00, user_buffer_size);
    if (length < user_buffer_size)
    {
        memcpy(payload_ptr, at, length);
        // printf("Body : %s \n ", at);
        return 0;
    }
    return -1;
}
/**
 * @brief
 *
 */
void http_parser_init_sub(void)
{

    parser = malloc(sizeof(http_parser));
    http_parser_init_t(parser, HTTP_RESPONSE);
}
/**
 * @brief
 *
 * @param response
 * @param payload
 * @param status_code
 * @param length
 * @return true
 * @return false
 */
bool parse_http_data_response(char *response, char *payload, uint16_t *status_code, uint16_t size_of_buff)
{
    user_buffer_size                      = size_of_buff;
    char response_data[RESPONSE_MAX_SIZE] = {0x00};
    memcpy(response_data, response, RESPONSE_MAX_SIZE);
    payload_ptr = payload;  // just copying the pointer for futhe processing
    uint8_t res = http_parser_execute_t(parser, &settings, response_data, strlen(response_data));
    if (res > 0)
    {
        /*Sucess In Parsing*/
        *status_code = parser->status_code;
        return true;
    }
    else
    {
        *status_code = 0;
        return false;
    }
    return false;
}
