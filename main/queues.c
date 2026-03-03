#include "queues.h"
#include "mesh/mesh_definitions.h"
#include "network/network_definitions.h"
#include "tcp/tcp_definitions.h"


QueueHandle_t Q_rfid                      = NULL;
QueueHandle_t Q_led                       = NULL;
QueueHandle_t Q_rgb_led                   = NULL;
QueueHandle_t Q_buzzer                    = NULL;
QueueHandle_t Q_node_tcp_write            = NULL;
QueueHandle_t Q_node_tcp_read             = NULL;
QueueHandle_t Q_node_tcp_read_write_error = NULL;

bool create_queues()
{
    Q_rfid                      = xQueueCreate(2, CARD_ID_SIZE);  // QueueHandle_t xQueueCreate( UBaseType_t uxQueueLength, UBaseType_t uxItemSize );
    Q_led                       = xQueueCreate(2, sizeof(int));
    Q_rgb_led                   = xQueueCreate(2, sizeof(int));
    Q_buzzer                    = xQueueCreate(2, sizeof(int));
    Q_node_tcp_write            = xQueueCreate(8, HTTP_REQ_SIZE);
    Q_node_tcp_read             = xQueueCreate(2, HTTP_RESP_PAYLOAD_SIZE);
    Q_node_tcp_read_write_error = xQueueCreate(4, sizeof(tcp_error_t));
    return true;
}