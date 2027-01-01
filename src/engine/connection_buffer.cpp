// srs/connection: writing a packet, and a connection that is packed up.
#include "connection.h"

extern "C" {
void _uassert(const char *expression, const char *filename, int lineno);
void *malloc(__SIZE_TYPE__ size);
void *memset(void *p, int c, __SIZE_TYPE__ size);
int memcmp(const void *a, const void *b, __SIZE_TYPE__ size);
__SIZE_TYPE__ strlen(const char *s);
void free(void *p);
}
int connection_is_terminated(connection_t *connection);
int connection_is_in_sync(connection_t *connection);
void connection_receive_list(connection_t *connection, message_list_t *messages);
int connection_parse_segment_body(connection_t *connection, const segment_header_t *header, segment_body_t *body, buffer_t *buffer);
void connection_record_segment(connection_t *connection, const segment_header_t *header, segment_body_t *body);
void connection_record_message(connection_t *connection, message_t *message, message_list_t *messages);
void connection_record_guaranteed_ack(connection_t *connection, unsigned short seqnum, unsigned long mask);
void connection_record_flush_ack(connection_t *connection, unsigned short flush);
void connection_record_state_acks(connection_t *connection, const state_ack_t *ack);
int connection_append_message(connection_t *connection, buffer_t *buffer, message_t *message, message_list_t *messages, unsigned short flush);
int connection_append_state(connection_t *connection, buffer_t *buffer, message_t *message, message_list_t *messages, unsigned short flush);
drdp_t *endpoint_get_drdp(endpoint_t *endpoint);
unsigned int endpoint_get_instance(endpoint_t *endpoint);
unsigned int endpoint_get_time(endpoint_t *endpoint);
int endpoint_has_connection(const endpoint_t *endpoint, const connection_t *connection);
void endpoint_connection_free_arrivals(connection_t *connection);
void _endpoint_connection_destroy(connection_t *connection, const char *filename, int lineno);
void endpoint_arrival_enqueue(endpoint_t *endpoint, message_t *message);
int drdp_is_client(drdp_t *drdp);
int drdp_is_software_endpoint(unsigned long id);
int drdp_is_local_hardware_endpoint(unsigned long id);
int drdp_is_remote_hardware_endpoint(unsigned long id);
void drdp_re_route_connections_to_endpoint(drdp_t *drdp, unsigned long from, unsigned long to);
char *drdp_format_endpoint1(unsigned long id);
char *drdp_format_endpoint2(unsigned long id);
int message_create(message_t **message, endpoint_t *endpoint, connection_t *connection, unsigned long src, unsigned long dst, const void *data, unsigned int size, unsigned char type, unsigned short flush, unsigned int time);
void message_destroy(message_t *message);
int message_get_time(const message_t *message);
int message_get_flush(const message_t *message);
unsigned short message_get_seqnum(const message_t *message);
int message_get_refnum_offset(const message_t *message);
int message_get_vlink_offset(int index);
int message_get_key_offset(int index);
void message_seqnum_remove_thru(message_seqnum_t *messages, unsigned short seqnum);
int uns16_cmp(const unsigned short *a, const unsigned short *b);
void vlist_init(vlist_t *list, int link_offset, int (*compare)(const void *a, const void *b), int key_offset);
void *vlist_peek_head(vlist_t *list);
void *vlist_get_next(vlist_t *list, void *item);
void *vlist_remove_head(vlist_t *list);
void vlist_add_tail(vlist_t *list, void *item);
void vlist_remove(vlist_t *list, void *item);
void *vlist_lookup(const vlist_t *list, void *key);
void route_send_reset_connection(route_t *route, unsigned long src, unsigned long dst, int type, unsigned int src_instance, unsigned int dst_instance);

int vlist_get_size(vlist_t *list);
struct message_seqnum_t;
int message_create_buffer(message_t **message, endpoint_t *endpoint, connection_t *connection, buffer_t *buffer);
unsigned long endpoint_get_id(const endpoint_t *endpoint);
char *drdp_format_endpoint(char *text, unsigned long id);
void buffer_read_uns8(buffer_t *buffer, unsigned char *value);
void buffer_read_uns16(buffer_t *buffer, unsigned short *value);
void buffer_read_uns32(buffer_t *buffer, unsigned int *value);
void buffer_read_uns64(buffer_t *buffer, unsigned long *value);
void buffer_read_offset_uns32(buffer_t *buffer, unsigned int *value, unsigned int offset);
void buffer_read_packed_int32(buffer_t *buffer, int *value);
void buffer_read_packed_uns64(buffer_t *buffer, unsigned long *value);
void buffer_readm_uns8(buffer_t *buffer, unsigned char *data, int count);
void buffer_readm_uns16(buffer_t *buffer, unsigned short *data, int count);
int connection_allocate_state_channels(connection_t *connection);
void connection_destroy(connection_t *connection);
void message_destroy_buffer(message_t *message, buffer_t *buffer);
unsigned int message_get_created(const message_t *message);
void buffer_append_uns8(buffer_t *buffer, unsigned char value);
void buffer_append_uns16(buffer_t *buffer, unsigned short value);
void buffer_append_uns32(buffer_t *buffer, unsigned int value);
void buffer_append_uns64(buffer_t *buffer, unsigned long value);
void buffer_append_offset_uns32(buffer_t *buffer, unsigned int value, unsigned int offset);
void buffer_append_packed_int32(buffer_t *buffer, int value);
void buffer_append_packed_uns64(buffer_t *buffer, unsigned long value);
void buffer_appendm_uns8(buffer_t *buffer, const unsigned char *data, int count);
void buffer_appendm_uns16(buffer_t *buffer, const unsigned short *data, int count);
void compress_flush_time_history_verified(buffer_t *buffer, unsigned int *times);
int endpoint_is_closed(endpoint_t *endpoint);
int endpoint_is_in_sync(endpoint_t *endpoint);
void drdp_endpoint_destroy(endpoint_t *endpoint);
int drdp_is_hardware_endpoint(unsigned long id);
int route_is_terminated(route_t *route);
void connection_terminate_reason(connection_t *connection, int now, unsigned char reason);
int connection_idle_check(connection_t *connection);
void connection_send_internal(connection_t *connection, const unsigned char *data, int size, int type);
void connection_get_next_message(connection_t *connection, message_list_t **list, unsigned int *time, int has_time);

static inline int connection_is_closed(connection_t *connection)
{
    return (connection->flags & 0x800) != 0;
}

inline int connection_is_sw_sw(connection_t *connection)
{
    int result = 0;
    if (drdp_is_software_endpoint(connection->src) && drdp_is_software_endpoint(connection->dst))
        result = 1;
    return result;
}

static inline void connection_get_ack_mask(connection_t *connection, unsigned long *mask)
{
    unsigned long arrived = 0;
    message_t *message = (message_t *)vlist_peek_head(&connection->reliable_flight);
    for (; message; message = (message_t *)vlist_get_next(&connection->reliable_flight, message)) {
        int bit = (short)(message_get_seqnum(message) - connection->reliable_acked) - 2;
        if (bit < 64) {
            arrived |= 1UL << bit;
            continue;
        }
        break;
    }
    *mask = arrived;
}

static inline int connection_append(connection_t *connection, buffer_t *buffer, message_list_t *messages, unsigned short flush)
{
    int result;
    message_t *message = (message_t *)vlist_peek_head((vlist_t *)messages);
    switch (message_get_type(message)) {
    case 249:
    case 250:
    case 251:
    case 252:
        result = connection_append_message(connection, buffer, message, messages, flush);
        break;
    default:
        result = connection_append_state(connection, buffer, message, messages, flush);
        break;
    }
    return result;
}

// Times wrap around.
static inline int uns32_gt(unsigned int a, unsigned int b)
{
    return (int)(a - b) > 0;
}

static inline int uns32_ge(unsigned int a, unsigned int b)
{
    return (int)(a - b) >= 0;
}

int connection_flush(connection_t *connection, buffer_t *buffer, int number)
{
    unsigned long mask;
    unsigned char ping;
    unsigned int time;
    message_list_t *list;
    int result;
    unsigned char flags = 0;
    unsigned short flush = connection->next_flush;

    drdp_format_endpoint1(connection->src);
    drdp_format_endpoint2(connection->dst);
    endpoint_get_time(connection->endpoint);
    connection->last_route_flush_number = number;
    if (endpoint_is_closed(connection->endpoint) && endpoint_is_in_sync(connection->endpoint)) {
        drdp_format_endpoint1(connection->src);
        drdp_endpoint_destroy(connection->endpoint);
        result = -3;
        goto done;
    }
    if (connection_is_closed(connection) && connection_is_in_sync(connection)) {
        drdp_format_endpoint1(connection->src);
        drdp_format_endpoint2(connection->dst);
        connection_terminate_reason(connection, 1, 10);
        _endpoint_connection_destroy(connection, "../drdp/connection.cpp", 1950);
        result = -3;
        goto done;
    }
    result = connection_idle_check(connection);
    if (result & 2) {
        result = -3;
        goto done;
    }
    if (result & 1) {
        result = -1;
        goto done;
    }
    if (!connection_is_sw_sw(connection) && !connection_is_closed(connection) && !endpoint_is_closed(connection->endpoint)
        && uns32_ge(endpoint_get_time(connection->endpoint), connection->guaranteed_time + 30000)) {
        ping = 18;
        drdp_format_endpoint1(connection->src);
        drdp_format_endpoint2(connection->dst);
        connection_send_internal(connection, &ping, 1, 249);
        if (connection->flags & 0x100) {
            result = -1;
            goto done;
        }
    }

    mask = 0;
    if ((connection->flags & 1) || (connection->flags & 2)) {
        flags |= 2;
        connection_get_ack_mask(connection, &mask);
        if (mask)
            flags |= 8;
    }
    if (connection->flags & 4)
        flags |= 0x10;
    if (connection->flags & 1) {
        flags |= 1;
        if (connection->f1150)
            flags |= 4;
    }
    if (connection->flags & 8)
        flags |= 0x40;
    if (connection->f1123 < 17)
        flags |= 0x20;
    buffer_append_uns8(buffer, flags);
    if (flags & 0x40)
        buffer_append_uns32(buffer, connection->dst_instance);
    buffer_append_uns16(buffer, flush);
    if (flags & 1) {
        buffer_append_uns16(buffer, connection->f1148);
        if (flags & 4)
            buffer_append_packed_uns64(buffer, connection->f1150);
    }
    if (flags & 2) {
        buffer_append_uns16(buffer, connection->reliable_acked);
        if (flags & 8)
            buffer_append_packed_uns64(buffer, mask);
    }
    if (flags & 0x10) {
        for (int i = 0; i < 248; i++) {
            if (connection->channels[i].receive_state) {
                buffer_append_uns8(buffer, i);
                buffer_append_uns16(buffer, connection->channels[i].received);
                connection->channels[i].receive_state--;
            }
        }
        buffer_append_uns8(buffer, 248);
    }
    if (buffer->error) {
        result = -2;
        goto done;
    }

    for (;;) {
        list = 0;
        connection_get_next_message(connection, &list, &time, 0);
        if (!list)
            break;
        if (drdp_is_hardware_endpoint(connection->src) || drdp_is_hardware_endpoint(connection->dst)) {
            message_t *message = (message_t *)vlist_peek_head((vlist_t *)list);
            unsigned int age = endpoint_get_time(connection->endpoint) - message_get_created(message);
            int silence = endpoint_get_time(connection->endpoint) - connection->arrival_time;
            int limit;
            if ((connection->flags & 0x40) && !route_is_terminated(connection->route))
                limit = connection->f1174;
            else
                limit = connection->f1170;
            if (age > connection->f1178) {
                connection_terminate_reason(connection, 1, 3);
                result = -1;
                goto done;
            }
            if (list == (message_list_t *)&connection->state_queue && (int)age > limit && silence > limit) {
                connection_terminate_reason(connection, 1, 2);
                result = -1;
                goto done;
            }
        }
        if (endpoint_get_time(connection->endpoint) < time)
            break;
        if (connection_append(connection, buffer, list, flush))
            break;
    }

    if (~connection->flags & 0x40)
        connection->rtt_max += 1000;
    if (connection->flags & 0x200) {
        if (!(uns32_gt(connection->fA4 + 2 * 120000, endpoint_get_time(connection->endpoint))))
            _uassert("uns32_gt( connection->time_last_flush + 2 * CONNECTION_IDLE_RESET, endpoint_get_time( connection->endpoint ) )", "../drdp/connection.cpp", 2194);
    } else {
        connection->instance_time = endpoint_get_time(connection->endpoint);
        connection->arrival_time = endpoint_get_time(connection->endpoint);
        connection->flags |= 0x200;
    }
    connection->flags &= ~0xF;
    connection->next_flush++;
    connection->flush_times[flush % 1024] = endpoint_get_time(connection->endpoint);
    connection->fA4 = endpoint_get_time(connection->endpoint);
    result = 0;
done:
    return result;
}

// Packs the messages of a list into the buffer, if there is one, and frees them.
static inline void message_list_destroy(vlist_t *list, buffer_t *buffer)
{
    message_t *message;
    if (buffer)
        buffer_append_packed_uns64(buffer, vlist_get_size(list));
    while ((message = (message_t *)vlist_remove_head(list)) != 0)
        message_destroy_buffer(message, buffer);
}

void connection_destroy_buffer(connection_t *connection, buffer_t *buffer)
{
    unsigned int now = endpoint_get_time(connection->endpoint);
    if (buffer) {
        unsigned char flags = 0;
        vlist_get_size(&connection->unreliable_queue);
        vlist_get_size(&connection->state_queue);
        vlist_get_size(&connection->reliable_queue);
        vlist_get_size(&connection->reliable_flight);
        buffer_appendm_uns8(buffer, (unsigned char *)&connection->magic, sizeof(connection->magic));
        if (!connection->app_info) {
            buffer_append_packed_int32(buffer, -1);
        } else {
            int length = strlen(connection->app_info);
            buffer_append_packed_int32(buffer, length);
            buffer_appendm_uns8(buffer, (unsigned char *)connection->app_info, length);
        }
        buffer_append_packed_uns64(buffer, connection->dst);
        buffer_append_uns32(buffer, connection->src_instance);
        buffer_append_uns32(buffer, connection->dst_instance);
        buffer_append_offset_uns32(buffer, connection->instance_time, now);
        buffer_append_offset_uns32(buffer, connection->fA4, now);
        buffer_append_offset_uns32(buffer, connection->arrival_time, now);
        buffer_append_offset_uns32(buffer, connection->instance_arrival_time, now);
        buffer_append_offset_uns32(buffer, connection->guaranteed_time, now);
        buffer_append_offset_uns32(buffer, connection->desired_flush_time, now);
        buffer_append_offset_uns32(buffer, connection->ack_time, now);
        compress_flush_time_history_verified(buffer, connection->flush_times);
        buffer_append_uns16(buffer, connection->flags);
        buffer_append_uns8(buffer, connection->rtt_index);
        buffer_append_uns8(buffer, connection->f1123);
        buffer_append_uns16(buffer, connection->rtt_max);
        buffer_appendm_uns16(buffer, connection->rtt_samples, 16);
        buffer_append_uns16(buffer, connection->next_flush);
        buffer_append_uns16(buffer, connection->f1148);
        buffer_append_uns16(buffer, connection->flush_time);
        buffer_append_uns64(buffer, connection->f1150);
        buffer_append_uns64(buffer, connection->f1158);
        buffer_append_uns16(buffer, connection->f1160);
        buffer_append_uns16(buffer, connection->reliable_acked);
        buffer_append_uns16(buffer, connection->f1164);
        buffer_append_uns64(buffer, connection->f1168);
        buffer_append_uns32(buffer, connection->f1170);
        buffer_append_uns32(buffer, connection->f1174);
        buffer_append_uns32(buffer, connection->f1178);
        if (connection->reset_message)
            flags |= 1;
        if (connection->channels)
            flags |= 2;
        buffer_append_uns8(buffer, flags);
    }

    message_list_destroy(&connection->unreliable_queue, buffer);
    message_list_destroy(&connection->state_queue, buffer);
    message_list_destroy(&connection->reliable_queue, buffer);
    message_list_destroy(&connection->reliable_flight, buffer);

    if (connection->channels) {
        for (int i = 0; i < 248; i++) {
            if (buffer) {
                buffer_append_uns16(buffer, connection->channels[i].sent);
                buffer_append_uns16(buffer, connection->channels[i].acked);
                buffer_append_uns16(buffer, connection->channels[i].received);
                buffer_append_uns8(buffer, connection->channels[i].receive_state);
                buffer_append_uns8(buffer, connection->channels[i].send_state);
            }
            message_list_destroy(&connection->channels[i].waiting, buffer);
            message_list_destroy(&connection->channels[i].early, buffer);
        }
        free(connection->channels);
        connection->channels = 0;
    }
    if (connection->reset_message) {
        message_destroy_buffer(connection->reset_message, buffer);
        connection->reset_message = 0;
    }
    connection->magic = *(const magic_t *)"NULL";
    free(connection);
}

// (Listed from connection_state.cpp; the caller below knows it.)
int connection_allocate_state_channels(connection_t *connection)
{
    int result = 0;
    if (!connection->channels) {
        connection->channels = (channel_t *)malloc(248 * sizeof(channel_t));
        result = -2;
        if (connection->channels) {
            for (int i = 0; i < 248; i++) {
                channel_t *channel = &connection->channels[i];
                channel->last = 0;
                channel->sent = 1;
                channel->received = 0;
                channel->acked = 0;
                channel->receive_state = 0;
                channel->send_state = 0;
                vlist_t *early = &channel->early;
                vlist_t *waiting = &channel->waiting;
                vlist_init(waiting, message_get_vlink_offset(0), (int (*)(const void *, const void *))uns16_cmp, message_get_key_offset(0));
                vlist_init(early, message_get_vlink_offset(0), (int (*)(const void *, const void *))uns16_cmp, message_get_key_offset(0));
            }
            result = 0;
        }
    }
    return result;
}

static inline void decompress_flush_time_history(buffer_t *buffer, unsigned int *times)
{
    unsigned int end;
    int i = 0;
    unsigned int *to = times;
    while (i < 1024) {
        unsigned long zeros = 0;
        buffer_read_packed_uns64(buffer, &zeros);
        while (zeros--) {
            times[i] = 0;
            to++;
            i++;
        }
        if (i == 1024)
            break;
        i++;
        buffer_read_uns32(buffer, to++);
    }
    buffer_read_uns32(buffer, &end);
}

static inline int message_seqnum_load(message_seqnum_t *messages, endpoint_t *endpoint, buffer_t *buffer)
{
    unsigned long count;
    buffer_read_packed_uns64(buffer, &count);
    for (int i = 0; i < count; i++) {
        message_t *message;
        int result = message_create_buffer(&message, endpoint, 0, buffer);
        if (result)
            return result;
        vlist_add_tail((vlist_t *)messages, message);
    }
    return 0;
}

static inline int message_list_load(message_list_t *messages, endpoint_t *endpoint, buffer_t *buffer)
{
    unsigned long count;
    buffer_read_packed_uns64(buffer, &count);
    for (int i = 0; i < count; i++) {
        message_t *message;
        int result = message_create_buffer(&message, endpoint, 0, buffer);
        if (result)
            return result;
        vlist_add_tail((vlist_t *)messages, message);
    }
    return 0;
}

static inline void conection_state_channel_fixup(connection_t *connection, message_list_t *messages)
{
    message_t *message = (message_t *)vlist_peek_head((vlist_t *)messages);
    while (message) {
        unsigned int type = message_get_type(message);
        if (type < 248) {
            channel_t *channel = connection->channels + type;
            channel->last = message;
        }
        message = (message_t *)vlist_get_next((vlist_t *)messages, message);
    }
}

// A connection from what connection_destroy_buffer has packed up. What went wrong is known here but never told to the caller.
// (Retail returns 0 whatever has happened; without the -2 that its siblings set here the loops below keep a register copy that retail does not have.)
int connection_create_buffer(connection_t **created, endpoint_t *endpoint, buffer_t *buffer)
{
    unsigned char flags = 0;
    int result = 0;
    unsigned int now = endpoint_get_time(endpoint);
    connection_t *connection = (connection_t *)malloc(sizeof(connection_t));

    if (!connection) {
        result = -2;
        goto done;
    }

    connection->endpoint = endpoint;
    connection->src = endpoint_get_id(endpoint);
    connection->app_ptr = 0;
    connection->route = 0;
    vlist_init(&connection->unreliable_queue, message_get_vlink_offset(0), 0, 0);
    vlist_init(&connection->state_queue, message_get_vlink_offset(0), 0, 0);
    vlist_init(&connection->reliable_queue, message_get_vlink_offset(0), (int (*)(const void *, const void *))uns16_cmp, message_get_key_offset(0));
    vlist_init(&connection->reliable_flight, message_get_vlink_offset(0), (int (*)(const void *, const void *))uns16_cmp, message_get_key_offset(0));
    connection->reset_message = 0;
    connection->channels = 0;

    buffer_readm_uns8(buffer, (unsigned char *)&connection->magic, sizeof(connection->magic));
    {
        int length;
        buffer_read_packed_int32(buffer, &length);
        connection->app_info = 0;
        if (length >= 0) {
            connection->app_info = (char *)malloc(length + 1);
            if (!(connection->app_info != 0))
                _uassert("connection->app_info != 0", "../drdp/connection.cpp", 835);
            buffer_readm_uns8(buffer, (unsigned char *)connection->app_info, length);
            connection->app_info[length] = 0;
        }
    }
    buffer_read_packed_uns64(buffer, &connection->dst);
    drdp_format_endpoint(connection->name, connection->dst);
    buffer_read_uns32(buffer, &connection->src_instance);
    buffer_read_uns32(buffer, &connection->dst_instance);
    buffer_read_offset_uns32(buffer, &connection->instance_time, now);
    buffer_read_offset_uns32(buffer, &connection->fA4, now);
    buffer_read_offset_uns32(buffer, &connection->arrival_time, now);
    buffer_read_offset_uns32(buffer, &connection->instance_arrival_time, now);
    buffer_read_offset_uns32(buffer, &connection->guaranteed_time, now);
    buffer_read_offset_uns32(buffer, &connection->desired_flush_time, now);
    buffer_read_offset_uns32(buffer, &connection->ack_time, now);
    decompress_flush_time_history(buffer, connection->flush_times);
    buffer_read_uns16(buffer, &connection->flags);
    buffer_read_uns8(buffer, &connection->rtt_index);
    buffer_read_uns8(buffer, &connection->f1123);
    buffer_read_uns16(buffer, &connection->rtt_max);
    buffer_readm_uns16(buffer, connection->rtt_samples, 16);
    buffer_read_uns16(buffer, &connection->next_flush);
    buffer_read_uns16(buffer, &connection->f1148);
    buffer_read_uns16(buffer, &connection->flush_time);
    buffer_read_uns64(buffer, &connection->f1150);
    buffer_read_uns64(buffer, &connection->f1158);
    buffer_read_uns16(buffer, &connection->f1160);
    buffer_read_uns16(buffer, &connection->reliable_acked);
    buffer_read_uns16(buffer, &connection->f1164);
    buffer_read_uns64(buffer, &connection->f1168);
    buffer_read_uns32(buffer, &connection->f1170);
    buffer_read_uns32(buffer, &connection->f1174);
    buffer_read_uns32(buffer, &connection->f1178);
    buffer_read_uns8(buffer, &flags);

    result = message_list_load((message_list_t *)&connection->unreliable_queue, endpoint, buffer);
    if (result)
        goto done;
    result = message_list_load((message_list_t *)&connection->state_queue, endpoint, buffer);
    if (result)
        goto done;
    result = message_seqnum_load((message_seqnum_t *)&connection->reliable_queue, endpoint, buffer);
    if (result)
        goto done;
    result = message_seqnum_load((message_seqnum_t *)&connection->reliable_flight, endpoint, buffer);
    if (result)
        goto done;
    if (flags & 2) {
        int i;
        result = connection_allocate_state_channels(connection);
        if (result)
            goto done;
        for (i = 0; i < 248; i++) {
            if (buffer) {
                buffer_read_uns16(buffer, &connection->channels[i].sent);
                buffer_read_uns16(buffer, &connection->channels[i].acked);
                buffer_read_uns16(buffer, &connection->channels[i].received);
                buffer_read_uns8(buffer, &connection->channels[i].receive_state);
                buffer_read_uns8(buffer, &connection->channels[i].send_state);
            }
            result = message_seqnum_load((message_seqnum_t *)&connection->channels[i].waiting, endpoint, buffer);
            if (result)
                goto done;
            result = message_seqnum_load((message_seqnum_t *)&connection->channels[i].early, endpoint, buffer);
            if (result)
                goto done;
        }
        conection_state_channel_fixup(connection, (message_list_t *)&connection->unreliable_queue);
        conection_state_channel_fixup(connection, (message_list_t *)&connection->state_queue);
        for (i = 0; i < 248; i++) {
        }
    }
    if (flags & 1) {
        result = message_create_buffer(&connection->reset_message, endpoint, connection, buffer);
        if (result)
            goto done;
    }
    *created = connection;
    connection = 0;
done:
    if (connection)
        connection_destroy(connection);
    return 0;
}
