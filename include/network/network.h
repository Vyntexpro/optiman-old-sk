#ifndef NETWORK_H_
#define NETWORK_H_
/**
 * @brief Starts the network functionality by initializing various tasks and components.
 *
 * This function initializes the necessary components and tasks for network operation. It performs the following steps:
 * 1. Initializes Wi-Fi.
 * 2. Initializes the node read task for handling incoming data.
 * 3. Initializes the node write task for handling outgoing data.
 * 4. If mesh networking is not included (CONFIG_MESH_INCLUDE is 0), initializes the TCP client read and write tasks.
 * 5. Initializes the heartbeat task for device status updates.
 */
void network_start();

#endif  // NETWORK_H_