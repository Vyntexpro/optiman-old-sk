#include "network.h"
#include "esp_log.h"
#include "mesh/heartbeat.h"
#include "mesh/node_dev_read.h"
#include "mesh/node_dev_write.h"
#include "network_definitions.h"
#include "tcp/tcp_definitions.h"
#include "wi_fi/wi_fi.h"
#include <stdlib.h>

node_read_t node_read;
node_write_t node_write;

void network_start(void)
{
    // data handling tasks
    wifi_initialize();
    node_read_init();
    node_write_init();
    // tcp tasks
    tcp_client_read_write_init();
    // heartbeat task (device status update)
    heartbeat_init();
}
