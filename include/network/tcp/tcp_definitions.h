#ifndef TCP_DEFINITIONS_H_
#define TCP_DEFINITIONS_H_
#include <errno.h>


#include "mesh/mesh_definitions.h"
#include "tcp_client_read.h"
#include "tcp_client_write.h"
#include "tcp_connect_socket.h"

#define TCP_WRITE_SIZE      700
#define TCP_READ_SIZE       1024 * 2
#define JSON_DATA_RECOVERED 1024 * 2

typedef struct
{
    int g_sockfd;
    int addr_family;
    int ip_protocol;
    uint8_t sock_ret;
    bool b_server_cnx_status;  // server status to show on 7 segment display
    bool is_sock_close;        // flag for successfull socket closure for closing socket only onece
    bool is_sock_connected;    // flag for successfull socket connection
} tcp_shared_data_t;

typedef enum
{
    NOT_READ_WRITE = 0x00,
    READ           = 0x01,
    WRITE          = 0x02,
} error_type_t;
typedef struct
{
    error_type_t error_type;
    int error_number;
} tcp_error_t;
typedef struct
{
    // char tcp_write_buf[TCP_WRITE_SIZE];
    char *tcp_write_buf;
} tcp_write_t;


typedef struct
{
    // char *tcp_read_buf;
    char tcp_read_buf[TCP_READ_SIZE];
    char json_data_recovered[JSON_DATA_RECOVERED];
} tcp_read_t;

typedef struct
{
    int isNodeTcpWritten;
    int nodeTcpWrittenTime;
} httpRequestTimeOut_t;

extern tcp_shared_data_t tcp;
extern tcp_read_t tcpRead;
extern tcp_write_t tcpWrite;
extern httpRequestTimeOut_t timeOut;

#endif  //TCP_DEFINITIONS_H_