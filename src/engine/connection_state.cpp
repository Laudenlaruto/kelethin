// srs/connection: state that belongs to a connection.
#include "connection.h"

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

void connection_free_outstanding(connection_t *connection)
{
    message_t *message;
    while ((message = (message_t *)vlist_remove_head(&connection->unreliable_queue)) != 0)
        message_destroy(message);
    while ((message = (message_t *)vlist_remove_head(&connection->state_queue)) != 0)
        message_destroy(message);
    while ((message = (message_t *)vlist_remove_head(&connection->reliable_flight)) != 0)
        message_destroy(message);
    while ((message = (message_t *)vlist_remove_head(&connection->reliable_queue)) != 0)
        message_destroy(message);
    if (connection->channels) {
        for (int i = 0; i < 248; i++) {
            channel_t *channel = &connection->channels[i];
            while ((message = (message_t *)vlist_remove_head(&channel->waiting)) != 0)
                message_destroy(message);
            while ((message = (message_t *)vlist_remove_head(&channel->early)) != 0)
                message_destroy(message);
        }
    }
}

int connection_message_get_desired_flush_time(connection_t *connection, message_t *message)
{
    int time = message_get_time(message) + connection->rtt_max + 100;
    if (connection->flags & 0x10) {
        unsigned short flush = connection->flush_time;
        if ((short)(flush - message_get_flush(message)) > 0)
            time = message_get_time(message);
    }
    return time;
}

// The list whose first message is the most urgent, and when it has to go.
void connection_get_next_message(connection_t *connection, message_list_t **list, unsigned int *time, int has_time)
{
    *list = 0;
    message_t *message = (message_t *)vlist_peek_head(&connection->unreliable_queue);
    if (message) {
        if (has_time) {
            if ((int)(message_get_time(message) - *time) < 0) {
                *time = message_get_time(message);
                *list = (message_list_t *)&connection->unreliable_queue;
            }
        } else {
            has_time = 1;
            *time = message_get_time(message);
            *list = (message_list_t *)&connection->unreliable_queue;
        }
    }
    vlist_t *state_queue = &connection->state_queue;
    message = (message_t *)vlist_peek_head(state_queue);
    if (message) {
        int desired = connection_message_get_desired_flush_time(connection, message);
        if (has_time) {
            if ((int)(desired - *time) < 0) {
                *time = desired;
                *list = (message_list_t *)state_queue;
            }
        } else {
            *time = desired;
            *list = (message_list_t *)state_queue;
        }
    }
}

void connection_tx_reset(connection_t *connection)
{
    message_t *message;
    drdp_format_endpoint1(connection->src);
    drdp_format_endpoint2(connection->dst);
    connection->src_instance = endpoint_get_instance(connection->endpoint);
    connection->instance_time = 0;
    connection->fA4 = 0;
    connection->flags &= ~0x240;
    connection->next_flush = 1;
    connection->f1160 = 1;
    connection->flush_time = 0;
    connection->f1150 = 0;
    connection->f1164 = 0;
    connection->f1168 = 0;
    if (connection->channels) {
        for (int i = 0; i < 248; i++) {
            channel_t *channel = &connection->channels[i];
            channel->sent = 1;
            channel->acked = 0;
            while ((message = (message_t *)vlist_remove_head(&channel->waiting)) != 0)
                message_destroy(message);
        }
    }
}

// The round trip time in use is the longest of the last sixteen.
void connection_add_rtt_sample(connection_t *connection, unsigned short rtt)
{
    connection->rtt_samples[connection->rtt_index] = rtt;
    connection->rtt_max = connection->rtt_samples[0];
    for (int i = 1; i < 16; i++)
        connection->rtt_max = connection->rtt_samples[i] < connection->rtt_max ? connection->rtt_max : connection->rtt_samples[i];
    connection->rtt_index++;
    connection->rtt_index %= 16;
}

void connection_record_acks(connection_t *connection, segment_body_t *body)
{
    if (body->flags & 0x40)
        connection->flags |= 0x40;
    if (body->flags & 1) {
        connection_record_flush_ack(connection, body->flush);
        if (body->flags & 4) {
            unsigned long mask = body->flush_mask;
            unsigned short flush = body->flush;
            while (mask) {
                int bit = mask & 1;
                mask >>= 1;
                flush--;
                if (bit)
                    connection_record_flush_ack(connection, flush);
            }
        }
        if (uns16_sub(body->flush, connection->flush_time) > 0)
            connection->flush_time = body->flush;
    }
    if (body->guaranteed)
        connection_record_guaranteed_ack(connection, body->reliable, body->reliable_mask);
    if (body->flags & 0x10)
        connection_record_state_acks(connection, body->acks);
}

void connection_record_state_acks(connection_t *connection, const state_ack_t *ack)
{
    int i = 0;
    unsigned char type = ack[0].type;
    unsigned short seqnum = ack[0].seqnum;
    while (type != 248) {
        channel_t *channel = &connection->channels[type];
        if (uns16_sub(seqnum, channel->acked) > 0) {
            if (channel->send_state == 2) {
                if (message_get_seqnum(channel->last) == seqnum) {
                    channel->send_state = 0;
                    vlist_remove(&connection->state_queue, channel->last);
                    message_destroy(channel->last);
                    channel->last = 0;
                }
            }
            channel->acked = seqnum;
            message_seqnum_remove_thru((message_seqnum_t *)&channel->waiting, channel->acked);
        }
        i++;
        type = ack[i].type;
        seqnum = ack[i].seqnum;
    }
}

void connection_record_flush_ack(connection_t *connection, unsigned short flush)
{
    unsigned short oldest = connection->next_flush - 1024;
    if (uns16_sub(flush, oldest) < 0)
        return;
    if (connection->flush_times[flush % 1024]) {
        unsigned int rtt = endpoint_get_time(connection->endpoint) - connection->flush_times[flush % 1024];
        connection->flush_times[flush % 1024] = 0;
        connection_add_rtt_sample(connection, rtt > 0xFFFF ? 0xFFFF : rtt);
    }
}

int connection_handle_segment(connection_t *connection, const segment_header_t *header, buffer_t *buffer)
{
    segment_body_t body;
    memset(&body, 0, sizeof(body));
    vlist_t *messages = &body.messages;
    vlist_init(messages, message_get_vlink_offset(0), 0, 0);
    drdp_format_endpoint1(connection->src);
    drdp_format_endpoint2(connection->dst);
    endpoint_get_time(connection->endpoint);
    int result = connection_parse_segment_body(connection, header, &body, buffer);
    if (result == 0) {
        if (body.newest && drdp_is_client(endpoint_get_drdp(connection->endpoint)) && drdp_is_software_endpoint(header->src))
            drdp_re_route_connections_to_endpoint(endpoint_get_drdp(connection->endpoint), header->src, header->route);
        connection_record_segment(connection, header, &body);
        result = 0;
    }
    while (vlist_peek_head(messages))
        message_destroy((message_t *)vlist_remove_head(messages));
    return result;
}

int connection_is_sw_sw(connection_t *connection)
{
    int result = 0;
    if (drdp_is_software_endpoint(connection->src) && drdp_is_software_endpoint(connection->dst))
        result = 1;
    return result;
}

// The other end may not know this connection yet.
static int connection_ignores_reset(connection_t *connection)
{
    int result = 0;
    unsigned int end = connection->instance_time + 120000;
    if (connection_is_sw_sw(connection) || !(connection->flags & 0x40) || (int)(end - endpoint_get_time(connection->endpoint)) > 0)
        result = 1;
    return result;
}

int connection_handle_reset(connection_t *connection, const segment_header_t *header)
{
    int result;
    if ((header->flags & 0x2000) && (connection->flags & 0x20) && connection->dst_instance != header->dst_instance) {
        result = -1;
    } else if ((header->flags & 0x40000) && connection->src_instance != header->src_instance) {
        result = -1;
    } else if (!(header->flags & 0x2000) && !(header->flags & 0x40000) && connection_ignores_reset(connection)) {
        result = -1;
    } else {
        unsigned char reason;
        drdp_format_endpoint1(connection->dst);
        drdp_format_endpoint2(connection->src);
        reason = 6;
        connection_terminate(connection, 0, &reason, 1);
        result = 0;
    }
    return result;
}

int connection_send_best_effort(connection_t *connection, const unsigned char *data, int size)
{
    message_t *message = 0;
    int result = message_create(&message, connection->endpoint, connection, connection->src, connection->dst, data, size, 252, 0xFFFF, endpoint_get_time(connection->endpoint));
    if (result == 0) {
        vlist_add_tail(&connection->unreliable_queue, message);
        message = 0;
    }
    if (message)
        message_destroy(message);
    return result;
}

// Bit n: message n + 2 after the last one of the row has arrived.
void connection_get_ack_mask(connection_t *connection, unsigned long *mask)
{
    unsigned long arrived = 0;
    message_t *message = (message_t *)vlist_peek_head(&connection->reliable_flight);
    for (; message; message = (message_t *)vlist_get_next(&connection->reliable_flight, message)) {
        int bit = uns16_sub(message_get_seqnum(message), connection->reliable_acked) - 2;
        if (bit < 64) {
            arrived |= 1UL << bit;
            continue;
        }
        break;
    }
    *mask = arrived;
}

int connection_append(connection_t *connection, buffer_t *buffer, message_list_t *messages, unsigned short flush)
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

void connection_record_state_message(connection_t *connection, message_t *message, message_t *old)
{
    unsigned short seqnum = message_get_seqnum(message);
    channel_t *channel = &connection->channels[message_get_type(message)];
    message_get_type(message);          // not used
    channel->received = seqnum;
    channel->receive_state = 2;
    int refnum = message_get_refnum_offset(message);
    if (refnum == 0)
        message_seqnum_remove_thru((message_seqnum_t *)&channel->early, seqnum - 32);
    else
        message_seqnum_remove_thru((message_seqnum_t *)&channel->early, seqnum - refnum);
    if (old)
        vlist_add_tail(&channel->early, old);
    endpoint_arrival_enqueue(connection->endpoint, message);
}

void connection_record_segment_messages(connection_t *connection, segment_body_t *body)
{
    if (body->state) {
        if (!(connection->flags & 0xF))
            connection->ack_time = endpoint_get_time(connection->endpoint) + 100;
        connection->flags |= body->state;
        for (int i = 0; i < body->type_count; i++)
            connection->channels[body->types[i]].receive_state = 2;
    }
    message_t *message;
    while ((message = (message_t *)vlist_remove_head(&body->messages)) != 0)
        connection_record_message(connection, message, (message_list_t *)&body->messages);
}

void connection_record_segment(connection_t *connection, const segment_header_t *header, segment_body_t *body)
{
    connection->arrival_time = endpoint_get_time(connection->endpoint);
    if (header->flags & 0x2000) {
        connection->instance_arrival_time = endpoint_get_time(connection->endpoint);
        if (~connection->flags & 0x20) {
            connection->flags |= 0x20;
            connection->dst_instance = header->dst_instance;
        }
        if (header->flags & 0x80000) {
            if ((connection->flags & 0xF) == 0)
                connection->ack_time = endpoint_get_time(connection->endpoint) + 100;
            connection->flags |= 9;
        }
    }
    if (body->newest) {
        if (connection->f1123 < 255)
            connection->f1123++;
        if (body->flags & 0x20)
            connection->flags &= ~0x10;
        else
            connection->flags |= 0x10;
    } else {
        connection->f1123 = 0;
    }
    if (body->newest) {
        connection->f1148++;
        connection->f1158 = connection->f1158 << 1 | 1;
        int missed = uns16_sub(body->flush_rx, connection->f1148);
        if (missed > 0)
            connection->f1158 <<= missed;
        connection->f1148 = body->flush_rx;
    } else {
        connection->f1158 |= 1UL << (uns16_sub(connection->f1148, body->flush_rx) - 1);
    }
    if (body->acks_us)
        connection_record_acks(connection, body);
    connection_record_segment_messages(connection, body);
    route_resort(connection);
}

// The last message of every channel, after the list was restored.
void conection_state_channel_fixup(connection_t *connection, message_list_t *messages)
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

int connection_has_reliable(connection_t *connection, unsigned short seqnum)
{
    int result = 0;
    if (uns16_sub(seqnum, connection->reliable_acked) <= 0 || vlist_lookup(&connection->reliable_queue, &seqnum) || vlist_lookup(&connection->reliable_flight, &seqnum))
        result = 1;
    return result;
}

void connection_send_reset(connection_t *connection, void *data, int size)
{
    if (!connection_is_terminated(connection))
        _uassert("connection_is_terminated( connection )", "../drdp/connection.cpp", 3721);
    route_send_reset_connection(connection->route, connection->src, connection->dst, (connection->flags & 0x20) == 0 ? 1 : 3, connection->src_instance, connection->dst_instance);
}

void connection_terminate(connection_t *connection, int now, void *reason, int size)
{
    if (~connection->flags & 0x100) {
        drdp_connection_terminate(endpoint_get_drdp(connection->endpoint), connection->dst, reason, size);
        if (!(drdp_is_hardware_endpoint(connection->dst) || drdp_is_hardware_endpoint(connection->src)))
            _uassert("drdp_is_hardware_endpoint( connection->remote_id ) || drdp_is_hardware_endpoint( connection->local_id )", "../drdp/connection.cpp", 3750);
        message_set_time(connection->reset_message, endpoint_get_time(connection->endpoint));
        void *data = message_get_data(connection->reset_message);
        memcpy(data, reason, size < message_get_size(connection->reset_message) ? size : message_get_size(connection->reset_message));
        endpoint_arrival_enqueue(connection->endpoint, connection->reset_message);
        connection->reset_message = 0;
        connection_free_outstanding(connection);
        connection->flags |= 0x100;
        if (now & 1)
            connection_send_reset(connection, reason, size);
    }
}

int connection_send_internal(connection_t *connection, const unsigned char *data, int size, int type)
{
    if (!(!connection_has_closed(connection)))
        _uassert("!connection_is_closed( connection )", "../drdp/connection.cpp", 1230);
    if (!(!endpoint_is_closed(connection->endpoint)))
        _uassert("!endpoint_is_closed( connection->endpoint )", "../drdp/connection.cpp", 1231);
    int result = 0;
    if (connection_is_terminated(connection))
        goto done;
    switch (type) {
    case 252:
        result = connection_send_best_effort(connection, data, size);
        if (result)
            goto done;
        break;
    case 249:
    case 251:
        result = connection_send_guaranteed(connection, data, size, type);
        if (result)
            goto done;
        break;
    default:
        result = connection_send_state(connection, data, size, type);
        if (result)
            goto done;
        break;
    }
    route_resort(connection);
    result = 0;
done:
    if (result)
        connection_terminate_reason(connection, 1, 7);
    return result;
}
