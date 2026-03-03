#ifndef TCP_CONNECT_SOCKET_H_
#define TCP_CONNECT_SOCKET_H_

#include "main.h"

/**
 * @brief Take Semaphore Mutex key
 * 
 * @param param  
 */
void socketSemaphoreTake(void *param);
/**
 * @brief Give Semaphore Mutex key
 * 
 * @param param 
 */
void socketSemaphoreGive(void *param);
/**
 * @brief Creates a TCP client socket and connects it to the specified IP address and port.
 *
 * This function creates a TCP client socket using the specified IP address and port.
 * It initializes the socket address structure with the provided IP address and port number.
 * Then, it creates a socket using the address family, socket type, and IP protocol.
 * If the socket creation fails, an error message is logged and the function returns -1.
 * If the socket creation is successful, it attempts to connect the socket to the destination address.
 * If the connection fails, an error message is logged, the socket is closed, and the function returns -1.
 * If the connection is successful, a success message is logged, the socket is marked as connected,
 * and the function returns 1.
 *
 * @param ip The IP address of the destination server.
 * @param port The port number of the destination server.
 * @return Returns 1 on successful connection, -1 on failure.
 */
int socket_tcp_client_create(const char *ip, uint16_t port);
/**
 * @brief Configure and connect sockets with the specific ip and port 
 * 
 */
void connectSocket(void);
/**
 * @brief Disconnects the TCP socket and performs necessary cleanup.
 *
 * This function disconnects the TCP socket by closing it. It updates the server connection status
 * to false and logs an error message indicating that the socket is closed.
 * Additionally, it resets the socket file descriptor and related variables to their default values,
 * indicating that the socket is no longer connected or open.
 */
void tcp_socket_disconnect(void);
/**
 * @brief shutdown and and disconnect sockets
 * 
 */
void disconnectSocket(void);
/**
 * @brief This Function Monitor the sockets
 * 
 */
void tcp_client_Monitor_init(void);
/**
 * @brief Check socket connectivity independently
 * 
 * @return int retrun 1 in case of success and -1 in case of failure
 */
int check_socket_connectivity(int);

#endif  //TCP_CONNECT_SOCKET_H_