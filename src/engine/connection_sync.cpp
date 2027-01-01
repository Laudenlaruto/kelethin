// srs/connection: resets, instances, and what is in step.
#include "connection.h"

void buffer_init(buffer_t *buffer, void *data, int size, int flags);
void buffer_append_uns8(buffer_t *buffer, unsigned char value);
void buffer_append_uns32(buffer_t *buffer, unsigned int value);
void buffer_append_string(buffer_t *buffer, const char *value);
int endpoint_connection_create(endpoint_t *endpoint, connection_t **connection, unsigned long dst, unsigned long route, unsigned int instance, int open);
unsigned long drdp_get_route_endpoint(drdp_t *drdp, unsigned long id);
int drdp_is_endpoint(unsigned long id);

void state_channel_init(state_channel_t *channel)
{
    vlist_t *waiting = &channel->waiting;
    vlist_t *early = &channel->early;
    channel->sent = 1;
    channel->received = 0;
    channel->acked = 0;
    channel->receive_state = 0;
    channel->send_state = 0;
    channel->last = 0;
    vlist_init(waiting, message_get_vlink_offset(0), (int (*)(const void *, const void *))uns16_cmp, message_get_key_offset(0));
    vlist_init(early, message_get_vlink_offset(0), (int (*)(const void *, const void *))uns16_cmp, message_get_key_offset(0));
}

void connection_rx_reset(connection_t *connection)
{
    connection->dst_instance = 0;
    connection->flags &= ~0x20;
    connection->f1123 = 0;
    connection->f1148 = 0;
    connection->reliable_acked = 0;
    drdp_format_endpoint1(connection->src);
    drdp_format_endpoint2(connection->dst);
    if (connection->channels) {
        for (int i = 0; i < 248; i++) {
            state_channel_t *channel = &connection->channels[i];
            channel->received = 0;
            channel->receive_state = 0;
            message_t *message;
            while ((message = (message_t *)vlist_remove_head(&channel->early)) != 0)
                message_destroy(message);
        }
    }
}

int connection_send_instance_local(connection_t *connection)
{
    int local = 0;
    int result = 0;
    unsigned int until = connection->instance_time + 120000;
    if (drdp_is_software_endpoint(connection->src))
        local = drdp_is_software_endpoint(connection->dst) != 0;
    if (local || !(connection->flags & 0x40) || (int)(until - endpoint_get_time(connection->endpoint)) > 0)
        result = 1;
    return result;
}

void connection_terminate_file_line(connection_t *connection, int reason, char *file, int line)
{
    if (~connection->flags & 0x100) {
        char data[256];
        buffer_t buffer;
        buffer_init(&buffer, data, sizeof(data), 1);
        buffer_append_uns8(&buffer, 16);
        buffer_append_string(&buffer, file);
        buffer_append_uns32(&buffer, line);
        connection_terminate(connection, reason, buffer.data, buffer.pos);
    }
}

int connection_open(connection_t **connection, endpoint_t *endpoint, unsigned long dst)
{
    if (!drdp_is_endpoint(dst))
        _uassert("drdp_is_endpoint( dst )", "../drdp/connection.cpp", 3865);
    unsigned long route = drdp_get_route_endpoint(endpoint_get_drdp(endpoint), dst);
    return endpoint_connection_create(endpoint, connection, dst, route, endpoint_get_instance(endpoint), 1);
}

int message_list_is_in_sync(message_list_t *messages)
{
    message_t *message = (message_t *)vlist_peek_head((vlist_t *)messages);
    while (message) {
        if (message_get_type(message) == 251 || message_get_type(message) == 250 || message_get_type(message) == 249)
            return 0;
        message = (message_t *)vlist_get_next((vlist_t *)messages, message);
    }
    return 1;
}
