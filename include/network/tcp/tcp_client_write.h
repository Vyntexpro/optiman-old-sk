#ifndef TCP_CLIENT_WRITE_H_
#define TCP_CLIENT_WRITE_H_

#include "main.h"
/**
 * @brief Initializes the TCP client write functionality.
 *
 * This function sets the default values for the tcpWrite structure and creates a task for the tcp_client_write_task.
 * The tcp_client_write_task is responsible for writing data to the TCP server.
 * The task is created with a specified stack size, priority, and pinned to a specific core.
 *
 * It is assumed that the tcpWrite structure has been declared and is accessible.
 */
void tcp_client_read_write_init(void);
#endif  //TCP_CLIENT_WRITE_H_