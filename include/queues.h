#ifndef QUEUES_H_
#define QUEUES_H_

#include "mesh/mesh_definitions.h"
// #include "network/network_definitions.h"

extern QueueHandle_t Q_rfid;
extern QueueHandle_t Q_led;
extern QueueHandle_t Q_rgb_led;

extern QueueHandle_t Q_buzzer;
extern QueueHandle_t Q_node_tcp_write;
extern QueueHandle_t Q_node_tcp_read;
extern QueueHandle_t Q_node_tcp_read_write_error;
/**
 * @brief Create a Queues object
 * 
 * @return true 
 * @return false 
 */
bool create_queues();


#endif  //QUEUES_H_