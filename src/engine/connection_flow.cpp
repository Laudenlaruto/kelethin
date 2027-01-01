// srs/connection: what arrives for a connection, what waits, and its end.
#include "connection.h"

int connection_idle_check(connection_t *connection)
{
    int result = 0;
    int sw_sw = drdp_is_software_endpoint(connection->src) && drdp_is_software_endpoint(connection->dst);
    if (sw_sw) {
        if ((connection->flags & 0x40) && (connection->flags & 0x200) && vlist_get_size(&connection->unreliable_queue) == 0
            && vlist_get_size(&connection->state_queue) == 0 && connection_acks_due(connection) == 0) {
            unsigned int now = endpoint_get_time(connection->endpoint);
            unsigned int end = connection->fA4 + 120000;
            if ((int)(now - end) >= 0) {
                connection_tx_reset(connection);
                result = 1;
            }
        }
        if (~connection->flags & 0x200) {
            if ((connection->flags & 0x20) && vlist_get_size(&connection->reliable_flight) == 0 && vlist_get_size(&connection->reliable_queue) == 0) {
                unsigned int now = endpoint_get_time(connection->endpoint);
                unsigned int end = connection->arrival_time + 360000;
                if ((int)(now - end) >= 0) {
                    drdp_format_endpoint1(connection->src);
                    drdp_format_endpoint2(connection->dst);
                    _endpoint_connection_destroy(connection, "../drdp/connection.cpp", 1877);
                    result |= 2;
                }
            }
        }
    }
    return result;
}

void connection_recalc_desired_flush_time(connection_t *connection)
{
    int sw_sw = drdp_is_software_endpoint(connection->src) && drdp_is_software_endpoint(connection->dst);
    if (sw_sw) {
        if ((connection->flags & 0x200))
            connection->desired_flush_time = connection->fA4 + 120000;
        else if ((connection->flags & 0x20))
            connection->desired_flush_time = connection->arrival_time + 360000;
        else
            connection->desired_flush_time = connection->arrival_time + 86400000;
    } else if (connection_has_closed(connection) || connection_is_terminated(connection)) {
        connection->desired_flush_time = connection->arrival_time + 86400000;
    } else {
        connection->desired_flush_time = connection->guaranteed_time + 30000;
    }
    message_list_t *list;
    unsigned int *time = &connection->desired_flush_time;
    connection_get_next_message(connection, &list, time, 1);
    if ((connection->flags & 0xF)) {
        if ((int)(*time - connection->ack_time) >= 0)
            *time = connection->ack_time;
    }
    if (connection_has_closed(connection) && connection_is_in_sync(connection)) {
        drdp_format_endpoint1(connection_get_src(connection));
        drdp_format_endpoint2(connection_get_dst(connection));
        connection->desired_flush_time = connection->arrival_time;
    }
    if (endpoint_is_closed(connection->endpoint) && endpoint_is_in_sync(connection->endpoint)) {
        drdp_format_endpoint1(connection_get_src(connection));
        drdp_format_endpoint2(connection_get_dst(connection));
        connection->desired_flush_time = connection->arrival_time;
    }
}

void connection_record_guaranteed_ack(connection_t *connection, unsigned short seqnum, unsigned long mask)
{
    vlist_t *queue = &connection->state_queue;
    message_t *message = (message_t *)vlist_peek_head(queue);
    while (message) {
        message_t *next = (message_t *)vlist_get_next(queue, message);
        if (message_get_type(message) == 251 || message_get_type(message) == 250 || message_get_type(message) == 249) {
            int ahead = uns16_sub(message_get_seqnum(message), seqnum);
            if (ahead <= 0) {
                vlist_remove(queue, message);
                message_destroy(message);
            } else if (ahead != 1) {
                unsigned int bit = ahead - 2;
                if (bit < 64) {
                    unsigned long flag = 1;
                    flag <<= bit;
                    if (flag & mask) {
                        vlist_remove(queue, message);
                        message_destroy(message);
                    }
                }
            }
        }
        message = next;
    }
    connection->f1164 = seqnum;
    connection->f1168 = mask;
}

// The delayed ones that are next in the row arrive. Those of one long message are put together.
void connection_move_delayed_to_arrivals(connection_t *connection)
{
    message_t *message;
    while ((message = (message_t *)vlist_peek_head(&connection->reliable_flight)) && message_get_seqnum(message) == (unsigned short)(connection->reliable_acked + 1)) {
        connection->reliable_acked++;
        vlist_remove_head(&connection->reliable_flight);
        if (message_get_type(message) == 250) {
            vlist_add_tail(&connection->reliable_queue, message);
        } else if (vlist_get_size(&connection->reliable_queue) == 0) {
            endpoint_arrival_enqueue(connection->endpoint, message);
        } else {
            vlist_add_tail(&connection->reliable_queue, message);
            unsigned int total_size = 0;
            message_t *part;
            for (part = (message_t *)vlist_peek_head(&connection->reliable_queue); part; part = (message_t *)vlist_get_next(&connection->reliable_queue, part))
                total_size += message_get_size(part);
            if (!(total_size < 0x80000))
                _uassert("total_size < DRDP_SEND_SIZE_MAX_GUARANTEED", "../drdp/connection.cpp", 2599);
            unsigned char type = message_get_type(message);
            unsigned short seqnum = message_get_seqnum((message_t *)vlist_peek_head(&connection->reliable_queue));
            int result = message_create(&message, connection->endpoint, connection, connection->dst, connection->src, 0, total_size, type, seqnum, endpoint_get_time(connection->endpoint));
            if (!(result == 0))
                _uassert("result == 0", "../drdp/connection.cpp", 2612);
            total_size = 0;
            message_t *next;
            while ((next = (message_t *)vlist_remove_head(&connection->reliable_queue)) != 0) {
                memcpy((char *)message_get_data(message) + total_size, message_get_data(next), message_get_size(next));
                total_size += message_get_size(next);
                message_destroy(next);
            }
            endpoint_arrival_enqueue(connection->endpoint, message);
        }
    }
}

static void connection_record_state(connection_t *connection, message_t *message, message_t *old)
{
    unsigned short seqnum = message_get_seqnum(message);
    channel_t *channel = &connection->channels[message_get_type(message)];
    message_get_type(message);          // not used
    channel->received = seqnum;
    channel->receive_state = 2;
    int offset = message_get_refnum_offset(message);
    if (offset == 0)
        message_seqnum_remove_thru((message_seqnum_t *)&channel->early, seqnum - 32);
    else
        message_seqnum_remove_thru((message_seqnum_t *)&channel->early, seqnum - offset);
    if (old)
        vlist_add_tail(&channel->early, old);
    endpoint_arrival_enqueue(connection->endpoint, message);
}

void connection_record_message(connection_t *connection, message_t *message, message_list_t *messages)
{
    switch (message_get_type(message)) {
    case 252:
    case 254:
    case 255:
        endpoint_arrival_enqueue(connection->endpoint, message);
        break;
    case 249:
    case 250:
    case 251:
        vlist_insert(&connection->reliable_flight, message);
        connection_move_delayed_to_arrivals(connection);
        break;
    default:
        connection_record_state(connection, message, (message_t *)vlist_remove_head((vlist_t *)messages));
        break;
    }
}

static int connection_list_is_in_sync(vlist_t *list)
{
    for (message_t *message = (message_t *)vlist_peek_head(list); message; message = (message_t *)vlist_get_next(list, message)) {
        if (message_get_type(message) == 251 || message_get_type(message) == 250 || message_get_type(message) == 249)
            return 0;
    }
    return 1;
}

int connection_is_in_sync(connection_t *connection)
{
    int result = connection_has_terminated(connection) || (connection->flags & 0x1000);
    if (!result) {
        if (connection_list_is_in_sync(&connection->unreliable_queue) && connection_list_is_in_sync(&connection->state_queue)) {
            connection->flags |= 0x1000;
            result = 1;
        }
    }
    return result;
}

void connection_receive_list(connection_t *connection, message_list_t *messages)
{
    message_t *message;
    while ((message = (message_t *)vlist_remove_head((vlist_t *)messages)) != 0) {
        message_set_connection(message, connection);
        switch (message_get_type(message)) {
        case 254:
        case 255:
            if (!(!"this makes no sense"))
                _uassert("!\"this makes no sense\"", "../drdp/connection.cpp", 3960);
            break;
        case 252:
            endpoint_arrival_enqueue(connection->endpoint, message);
            break;
        case 249:
        case 250:
        case 251: {
            unsigned short seqnum = message_get_seqnum(message);
            int known = 0;
            if (uns16_sub(seqnum, connection->reliable_acked) <= 0 || vlist_lookup(&connection->reliable_queue, &seqnum) || vlist_lookup(&connection->reliable_flight, &seqnum))
                known = 1;
            if (known) {
                message_destroy(message);
            } else {
                vlist_insert(&connection->reliable_flight, message);
                connection_move_delayed_to_arrivals(connection);
            }
            break;
        }
        default: {
            int result = connection_allocate_state_channels(connection);
            if (!(result == 0))
                _uassert("result == 0", "../drdp/connection.cpp", 3994);
            channel_t *channel = &connection->channels[message_get_type(message)];
            int ahead = uns16_sub(message_get_seqnum(message), channel->received);
            if (ahead <= 0) {
                message_destroy(message);
            } else {
                if (!(ahead < 4096))
                    _uassert("uns16_sub( seqnum, state_channel->rx ) < CONNECTION_MAX_OUTSTANDING_STATE", "../drdp/connection.cpp", 4005);
                connection_record_state(connection, message, 0);
            }
            break;
        }
        }
    }
}

void connection_rx_reset(connection_t *connection)
{
    message_t *message;
    connection->dst_instance = 0;
    connection->flags &= ~0x20;
    connection->f1123 = 0;
    connection->f1148 = 0;
    connection->reliable_acked = 0;
    drdp_format_endpoint1(connection->src);
    drdp_format_endpoint2(connection->dst);
    if (connection->channels) {
        for (int i = 0; i < 248; i++) {
            channel_t *channel = &connection->channels[i];
            channel->received = 0;
            channel->receive_state = 0;
            while ((message = (message_t *)vlist_remove_head(&channel->early)) != 0)
                message_destroy(message);
        }
    }
}

// Both ends are here: the messages go straight from one to the other.
void connection_short_circuit(connection_t *from, connection_t *to)
{
    if (to->flags & 0x20) {
        if (to->dst_instance != from->src_instance)
            connection_rx_reset(to);
    }
    to->flags |= 0x20;
    to->dst_instance = from->src_instance;
    from->flags |= 0x40;
    connection_receive_list(to, (message_list_t *)&from->state_queue);
    connection_receive_list(to, (message_list_t *)&from->unreliable_queue);
}
