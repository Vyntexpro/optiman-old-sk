#ifndef NODE_DEV_WRITE_H_
#define NODE_DEV_WRITE_H_

#include "main.h"
#include "mesh/mesh_definitions.h"
#include "network/network_definitions.h"
#include "queues.h"
/**
 * @brief Create a Task to decide which api to hit and send it to instance_node_write_task
 * 
 */
void node_write_init();
/**
 * @brief make http payload then make a http request and send it Queue
 * 
 * @param api API Number
 */
void instant_node_write_task(api_t api);


#endif  //NODE_DEV_WRITE_H_