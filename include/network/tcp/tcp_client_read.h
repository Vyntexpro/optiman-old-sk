#ifndef TCP_CLIENT_READ_H_
#define TCP_CLIENT_READ_H_

#include "main.h"
/**
 * @brief Initializes the TCP client read functionality.
 *
 * This function sets the default values for the tcpRead structure and creates a task for the tcp_client_read_task.
 * The tcp_client_read_task is responsible for reading data from the TCP server.
 * The task is created with a specified stack size, priority, and pinned to a specific core.
 *
 * It is assumed that the tcpRead structure has been declared and is accessible.
 */
void tcp_client_read_init(void);

#endif