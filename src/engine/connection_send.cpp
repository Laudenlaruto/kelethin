// srs/connection: a new connection, and what is sent over it.
#include "drdptypes.h"
#include "connection.h"

void buffer_append_uns8(buffer_t *buffer, unsigned char value);
void buffer_append_uns16(buffer_t *buffer, unsigned short value);
void buffer_appendm_uns8(buffer_t *buffer, const unsigned char *data, int count);
void run_length_encode(const unsigned char *data, unsigned int size, buffer_t *buffer);
void message_set_seqnum(message_t *message, unsigned short seqnum);
void message_set_flush(message_t *message, unsigned short flush);
void connection_terminate_reason(connection_t *connection, int now, unsigned char reason);
void connection_init(connection_t *connection);
char *drdp_format_endpoint(char *text, unsigned long id);

typedef int (*vlist_compare_t)(const void *a, const void *b);

void connection_init(connection_t *connection)
{
    vlist_t *unreliable_queue = &connection->unreliable_queue;
    vlist_t *state_queue = &connection->state_queue;
    vlist_t *reliable_queue = &connection->reliable_queue;
    vlist_t *reliable_flight = &connection->reliable_flight;
    connection->magic = *(const magic_t *)"CONNECTION";
    connection->endpoint = 0;
    connection->route = 0;
    connection->app_ptr = 0;
    connection->app_info = 0;
    connection->src = 0;
    connection->dst = 0;
    vlist_init(unreliable_queue, message_get_vlink_offset(0), 0, 0);
    vlist_init(state_queue, message_get_vlink_offset(0), 0, 0);
    vlist_init(reliable_queue, message_get_vlink_offset(0), (vlist_compare_t)uns16_cmp, message_get_key_offset(0));
    vlist_init(reliable_flight, message_get_vlink_offset(0), (vlist_compare_t)uns16_cmp, message_get_key_offset(0));
    connection->reset_message = 0;
    connection->instance_time = 0;
    connection->fA4 = 0;
    connection->dst_instance = 0;
    connection->flags = 0;
    connection->rtt_index = 0;
    connection->f1123 = 0;
    memset(connection->rtt_samples, 0, sizeof(connection->rtt_samples));
    connection->rtt_max = 1000;
    memset(connection->flush_times, 0, sizeof(connection->flush_times));
    connection->next_flush = 1;
    connection->f1148 = 0;
    connection->flush_time = 0;
    connection->f1150 = 0;
    memset(&connection->f1158, 255, sizeof(connection->f1158));
    connection->f1160 = 1;
    connection->f1170 = 5000;
    connection->f1174 = 30000;
    connection->f1178 = 60000;
    connection->last_route_flush_number = -1;
    connection->reliable_acked = 0;
    connection->f1164 = 0;
    connection->f1168 = 0;
    connection->channels = 0;
}

int connection_create(connection_t **out, endpoint_t *endpoint, unsigned long dst, unsigned int instance, int flags)
{
    int result = -2;
    connection_t *connection = (connection_t *)malloc(sizeof(connection_t));
    if (connection) {
        connection_init(connection);
        connection->endpoint = endpoint;
        connection->src = endpoint_get_id(endpoint);
        connection->dst = dst;
        connection->desired_flush_time = endpoint_get_time(endpoint);
        connection->arrival_time = endpoint_get_time(endpoint);
        connection->instance_arrival_time = endpoint_get_time(endpoint);
        connection->guaranteed_time = endpoint_get_time(endpoint);
        connection->src_instance = instance;
        drdp_format_endpoint(connection->name, connection->dst);
        if (flags & 1) {
            connection->dst_instance = connection->src_instance;
            connection->flags |= 0xA0;
        }
        if (flags & 2)
            connection->flags |= 0x40;
        if (!connection_is_sw_sw(connection)) {
            result = message_create(&connection->reset_message, endpoint, connection, connection->dst, connection->src, 0, 256, 253, 0xFFFF, endpoint_get_time(endpoint));
            if (result)
                goto failed;
        }
        *out = connection;
        connection = 0;
        result = 0;
    failed:
        if (connection)
            connection_destroy(connection);
    }
    return result;
}

// Exact, proposed: the pointer `messages` to the local list (retail has its address in s5 before the first call, 0x0101F890).
// 4096 messages may be on their way.
static inline int connection_window_is_full(const connection_t *connection)
{
    return uns16_sub(connection->f1160, connection->f1164 + 4096) > 0;
}

// Parts of 1300 bytes. All or nothing.
int connection_send_guaranteed(connection_t *connection, const unsigned char *data, int size, int type)
{
    message_t *message = 0;
    int result;
    int sent = 0;
    vlist_t list;
    vlist_t *messages = &list;
    vlist_init(messages, message_get_vlink_offset(0), 0, 0);
    connection->guaranteed_time = endpoint_get_time(connection->endpoint);
    do {
        int part = size - sent;
        if ((unsigned int)part > 1300)
            part = 1300;
        int last = (unsigned int)(sent + part) >= (unsigned int)size;
        unsigned char part_type = last ? type : 250;
        if (connection_window_is_full(connection)) {
            if (!(!connection_is_sw_sw(connection)))
                _uassert("!connection_is_sw_sw( connection )", "../drdp/connection.cpp", 1060);
            result = -1;
            goto done;
        }
        unsigned int time = endpoint_get_time(connection->endpoint);
        endpoint_t *endpoint = connection->endpoint;
        int seqnum = connection->f1160;
        connection->f1160 = seqnum + 1;
        result = message_create(&message, endpoint, connection, connection->src, connection->dst, data + sent, part, part_type, seqnum, time);
        sent += 1300;
        if (result)
            goto done;
        vlist_add_tail(messages, message);
    } while (sent == 0 || (unsigned int)sent < (unsigned int)size);
    vlist_get_size(messages);
    while (vlist_peek_head(messages)) {
        message_get_seqnum((message_t *)vlist_peek_head(messages));
        message_get_size((message_t *)vlist_peek_head(messages));
        vlist_add_tail(&connection->unreliable_queue, vlist_remove_head(messages));
    }
    result = 0;
done:
    while (vlist_peek_head(messages))
        message_destroy((message_t *)vlist_remove_head(messages));
    return result;
}

int connection_send_state(connection_t *connection, const unsigned char *data, int size, int type)
{
    message_t *message = 0;
    channel_t *channel;
    int same;
    int result = -1;
    if (type >= 248)
        goto done;
    result = connection_allocate_state_channels(connection);
    if (result)
        goto done;
    channel = &connection->channels[type];
    if (channel->last)
        message = channel->last;
    else
        message = (message_t *)vlist_peek_tail(&channel->waiting);
    if (message) {
        same = 0;
        if (message_get_size(message) == (unsigned int)size && memcmp(data, message_get_data(message), size) == 0)
            same = 1;
    } else {
        same = size == 0;
    }
    if (!same) {
        result = message_create(&message, connection->endpoint, connection, connection->src, connection->dst, data, size, type, 0xFFFF, endpoint_get_time(connection->endpoint));
        if (result)
            goto done;
        switch (channel->send_state) {
        case 0:
            vlist_add_tail(&connection->unreliable_queue, message);
            break;
        case 1:
            vlist_replace(&connection->unreliable_queue, channel->last, message);
            break;
        case 2:
            vlist_add_tail(&connection->unreliable_queue, message);
            vlist_remove(&connection->state_queue, channel->last);
            break;
        }
        if (channel->last)
            message_destroy(channel->last);
        channel->last = message;
        channel->send_state = 1;
    }
    result = 0;
done:
    return result;
}

static void buffer_append_message_size(buffer_t *buffer, unsigned short size)
{
    if (size < 255) {
        buffer_append_uns8(buffer, size);
    } else {
        buffer_append_uns8(buffer, 255);
        buffer_append_uns16(buffer, size);
    }
}

int connection_append_message(connection_t *connection, buffer_t *buffer, message_t *message, message_list_t *messages, unsigned short flush)
{
    unsigned char type = message_get_type(message);
    int size = message_get_size(message);
    unsigned short seqnum = message_get_seqnum(message);
    int need = size + 4;
    if ((unsigned char)(type - 249) < 3)
        need = size + 6;
    if (buffer->size < buffer->pos + need)
        return -1;
    message = (message_t *)vlist_remove_head((vlist_t *)messages);
    buffer_append_uns8(buffer, type);
    buffer_append_message_size(buffer, size);
    if ((unsigned char)(type - 249) < 3)
        buffer_append_uns16(buffer, seqnum);
    buffer_appendm_uns8(buffer, (unsigned char *)message_get_data(message), size);
    if ((unsigned char)(type - 249) < 3) {
        message_set_time(message, endpoint_get_time(connection->endpoint));
        message_set_flush(message, flush);
        vlist_add_tail(&connection->state_queue, message);
        message_get_type(message);
    } else {
        message_destroy(message);
    }
    return 0;
}

static inline void xor_uns8(unsigned char *out, const unsigned char *a, const unsigned char *b, int count)
{
    for (int i = 0; i < count; i++)
        out[i] = a[i] ^ b[i];
}

int connection_append_state(connection_t *connection, buffer_t *buffer, message_t *message, message_list_t *messages, unsigned short flush)
{
    unsigned char difference[1300];
    message_t *copy;
    int offset = 0;
    unsigned char type = message_get_type(message);
    unsigned short size = message_get_size(message);
    channel_t *channel = &connection->channels[type];
    if (buffer->pos > 300 || buffer->size < buffer->pos + size + 27)
        return -1;
    if (uns16_sub(channel->sent + 1, channel->acked) == 4096) {
        connection_terminate_reason(connection, 1, 8);
        return -1;
    }
    if (channel->send_state == 1) {
        message_set_seqnum(message, channel->sent++);
        int result = message_create(&copy, connection->endpoint, connection, connection->src, connection->dst, message_get_data(message), message_get_size(message), message_get_type(message),
                                    message_get_seqnum(message), endpoint_get_time(connection->endpoint));
        if (!(result == 0))
            _uassert("result == 0", "../drdp/connection.cpp", 1540);
        vlist_add_tail(&channel->waiting, copy);
    }
    unsigned short seqnum = message_get_seqnum(message);
    message_seqnum_remove_thru((message_seqnum_t *)&channel->waiting, seqnum - 32);
    message_t *old = (message_t *)vlist_peek_head(&channel->waiting);
    if (old) {
        if (message_get_seqnum(old) == channel->acked) {
            offset = (unsigned char)(seqnum - message_get_seqnum(old));
            int common = message_get_size(message) < message_get_size(old) ? message_get_size(message) : message_get_size(old);
            xor_uns8(difference, (unsigned char *)message_get_data(message), (unsigned char *)message_get_data(old), common);
            memcpy(difference + common, (unsigned char *)message_get_data(message) + common, message_get_size(message) - common);
        } else {
            memcpy(difference, message_get_data(message), message_get_size(message));
        }
    }
    message = (message_t *)vlist_remove_head((vlist_t *)messages);
    buffer_append_uns8(buffer, type);
    buffer_append_message_size(buffer, size);
    buffer_append_uns16(buffer, seqnum);
    buffer_append_uns8(buffer, offset);
    run_length_encode(difference, size, buffer);
    if (!(!buffer->error))
        _uassert("!buffer->overflow", "../drdp/connection.cpp", 1593);
    channel->send_state = 2;
    message_set_time(message, endpoint_get_time(connection->endpoint));
    message_set_flush(message, flush);
    vlist_add_tail(&connection->state_queue, message);
    return 0;
}
