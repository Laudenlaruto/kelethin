// srs/route: when a route has something to send, and the resets that wait.
#include "drdptypes.h"

extern "C" {
void _uassert(const char *expression, const char *filename, int lineno);
void free(void *p);
int memcmp(const void *a, const void *b, __SIZE_TYPE__ size);
void *memset(void *p, int c, __SIZE_TYPE__ size);
}
void *vtree_peek_first(vtree_t *tree);
void *vtree_get_next(vtree_t *tree, void *item);
void *vlist_remove_head(vlist_t *list);
void vlist_add_tail(vlist_t *list, void *item);
int vset_get_size(vset_t *set);
void vset_add(vset_t *set, const void *item);
void vset_remove_all(vset_t *set);
int vset_remove_first(vset_t *set, void *item);
unsigned int drdp_get_time(const drdp_t *drdp);
int drdp_is_hardware_endpoint(unsigned long id);
char *drdp_format_endpoint1(unsigned long id);
char *drdp_format_endpoint2(unsigned long id);
char *drdp_format_endpoint3(unsigned long id);
void drdp_resort(route_t *route);
unsigned int bandwidth_get_flush_time(bandwidth_t *bandwidth, unsigned int now);
unsigned int connection_get_desired_flush_time(connection_t *connection);
unsigned long connection_get_src(const connection_t *connection);
unsigned long connection_get_dst(const connection_t *connection);
void connection_terminate_reason(connection_t *connection, int now, unsigned char reason);
int message_create(message_t **message, endpoint_t *endpoint, connection_t *connection, unsigned long src, unsigned long dst, const void *data, unsigned int size, unsigned char type, unsigned short seqnum, unsigned int time);
void message_destroy(message_t *message);
int buffer_bytes_remaining(buffer_t *buffer);
void buffer_copy(buffer_t *from, buffer_t *to, int size);
void buffer_append_segment_header(buffer_t *buffer, segment_header_t *header);

void *vtree_remove(vtree_t *tree, void *item);
void vtree_insert(vtree_t *tree, void *item);
void *vlist_peek_head(vlist_t *list);
void drdp_endpoint_to_address(unsigned long id, unsigned char *ip, unsigned short *port, unsigned short *number);
void drdp_remap_address_to_route(drdp_t *drdp, const drdp_addr_t *from, drdp_addr_t *to);
unsigned short drdp_get_port_drdp(const drdp_t *drdp);
void drdp_crc_send(drdp_t *drdp, const drdp_addr_t *to, buffer_t *buffer, int simulated, int a4, int a5);
char *drdp_format_addr1(const drdp_addr_t *addr);
char *drdp_format_addr2(const drdp_addr_t *addr);
void bandwidth_send(bandwidth_t *bandwidth, unsigned int now, int size);
void buffer_init(buffer_t *buffer, void *data, int size, int swap);
void buffer_append_uns16(buffer_t *buffer, unsigned short value);
void buffer_appendm_uns8(buffer_t *buffer, const unsigned char *data, int count);
unsigned int message_get_size(const message_t *message);
unsigned char *message_get_data(message_t *message);
int connection_flush(connection_t *connection, buffer_t *buffer, int number);
int connection_get_last_route_flush_number(connection_t *connection);
int connection_send_instance_local(connection_t *connection);
int connection_has_instance_ack(connection_t *connection);
unsigned int connection_get_instance_local(connection_t *connection);
int connection_send_instance_push(const connection_t *connection);
int connection_get_debug(connection_t *connection);
void connection_recalc_desired_flush_time(connection_t *connection);

int route_is_valid(route_t *route)
{
    return memcmp(route, "ROUTE", 4) == 0;
}

void route_destroy(route_t *route)
{
    if (!(route_is_valid(route)))
        _uassert("route_is_valid( route )", "../drdp/route.cpp", 219);
    route->magic = *(const magic_t *)"NULL";
    message_t *message;
    while ((message = (message_t *)vlist_remove_head(&route->messages)) != 0)
        message_destroy(message);
    vset_remove_all(&route->reset_connections);
    vset_remove_all(&route->reset_endpoints);
    free(route);
}

void route_recalc_desired_flush_time(route_t *route)
{
    connection_t *connection = (connection_t *)vtree_peek_first(&route->connections);
    if (route->terminated || !connection)
        route->flush_time = drdp_get_time(route->drdp) + 86400000;
    else
        route->flush_time = connection_get_desired_flush_time(connection);
    if (vset_get_size(&route->reset_connections) != 0 || vset_get_size(&route->reset_endpoints) != 0) {
        unsigned int desired = route->flush_time;
        if ((int)(desired - drdp_get_time(route->drdp)) >= 0)
            route->flush_time = drdp_get_time(route->drdp);
    }
    unsigned int time = bandwidth_get_flush_time(&route->bandwidth, drdp_get_time(route->drdp));
    if ((int)(time - route->flush_time) > 0)
        route->flush_time = time;
}

void route_terminate(route_t *route, unsigned char reason)
{
    vtree_t *connections = &route->connections;
    connection_t *connection = (connection_t *)vtree_peek_first(connections);
    while (connection) {
        if (drdp_is_hardware_endpoint(connection_get_src(connection)) || drdp_is_hardware_endpoint(connection_get_dst(connection)))
            connection_terminate_reason(connection, 0, reason);
        connection = (connection_t *)vtree_get_next(connections, connection);
    }
    route->terminated = 1;
}

void route_flush_reset_connection(route_t *route, buffer_t *buffer)
{
    reset_connection_t reset;
    segment_header_t header;
    while (buffer_bytes_remaining(buffer) >= 64 && vset_remove_first(&route->reset_connections, &reset) == 0) {
        memset(&header, 0, sizeof(header));
        header.flags = 0x10000;
        header.src = reset.src;
        header.dst = reset.dst;
        drdp_format_endpoint1(header.src);
        drdp_format_endpoint2(header.dst);
        if (reset.type & 1) {
            header.flags |= 0x2000;
            header.dst_instance = reset.dst_instance;
        }
        if (reset.type & 2) {
            header.flags |= 0x40000;
            header.src_instance = reset.src_instance;
        }
        buffer_append_segment_header(buffer, &header);
    }
}

void route_flush_reset_endpoint(route_t *route, buffer_t *buffer)
{
    unsigned long id;
    segment_header_t header;
    while (buffer_bytes_remaining(buffer) >= 64 && vset_remove_first(&route->reset_endpoints, &id) == 0) {
        memset(&header, 0, sizeof(header));
        header.src = id;
        header.flags = 0x20000;
        drdp_format_endpoint1(header.src);
        buffer_append_segment_header(buffer, &header);
    }
}

void route_forward_segment(route_t *route, segment_header_t *header, buffer_t *buffer)
{
    message_t *message;
    buffer_t copy;
    header->flags |= 0x8000;
    buffer_append_segment_header(&copy, header);
    buffer_copy(buffer, &copy, header->size);
    if (message_create(&message, 0, 0, 0, 0, copy.data, copy.pos, 0, 0, drdp_get_time(route->drdp)) == 0) {
        vlist_add_tail(&route->messages, message);
        drdp_get_time(route->drdp);
        drdp_format_endpoint3(route->id);
    }
}

int reset_connection_cmp(const reset_connection_t *a, const reset_connection_t *b)
{
    if (a->src > b->src)
        return 1;
    if (a->src < b->src)
        return -1;
    if (a->dst > b->dst)
        return 1;
    if (a->dst < b->dst)
        return -1;
    if (a->type > b->type)
        return 1;
    if (a->type < b->type)
        return -1;
    if (a->dst_instance > b->dst_instance)
        return 1;
    if (a->dst_instance < b->dst_instance)
        return -1;
    if (a->src_instance > b->src_instance)
        return 1;
    if (a->src_instance < b->src_instance)
        return -1;
    return 0;
}

void route_send_reset_connection(route_t *route, unsigned long src, unsigned long dst, int type, unsigned int dst_instance, unsigned int src_instance)
{
    reset_connection_t reset;
    memset(&reset, 0, sizeof(reset));
    reset.src = src;
    reset.dst = dst;
    reset.type = type;
    if (type & 1)
        reset.dst_instance = dst_instance;
    if (type & 2)
        reset.src_instance = src_instance;
    vset_add(&route->reset_connections, &reset);
    drdp_resort(route);
}

// Sends what the route has to send, as much as one packet takes: resets, forwarded segments, then what the connections have.
void route_flush(route_t *route)
{
    unsigned char data[1500];
    unsigned char segment[1500];
    buffer_t out;
    buffer_t part;
    drdp_addr_t addr;
    drdp_addr_t remapped;
    unsigned short number;
    int debug = 0;

    buffer_init(&out, data, sizeof(data), 1);
    drdp_endpoint_to_address(route->id, addr.ip, &addr.port, &number);
    drdp_remap_address_to_route(route->drdp, &addr, &remapped);
    buffer_append_uns16(&out, drdp_get_port_drdp(route->drdp));
    buffer_append_uns16(&out, number);
    int start = out.pos;
    drdp_format_endpoint1(route->id);
    drdp_get_time(route->drdp);
    route_flush_reset_connection(route, &out);
    route_flush_reset_endpoint(route, &out);

    message_t *message;
    vlist_t *messages = &route->messages;
    while ((message = (message_t *)vlist_peek_head(messages)) != 0 && message_get_size(message) < (unsigned int)buffer_bytes_remaining(&out)) {
        message_get_size(message);
        buffer_appendm_uns8(&out, message_get_data(message), message_get_size(message));
        vlist_remove_head(messages);
        message_destroy(message);
    }

    connection_t *connection;
#define connections (&route->connections)
    while ((connection = (connection_t *)vtree_peek_first(connections)) != 0) {
        if ((int)(connection_get_desired_flush_time(connection) - drdp_get_time(route->drdp)) > 0)
            break;
        if (buffer_bytes_remaining(&out) < 128)
            break;
        if (connection_get_last_route_flush_number(connection) == route->flush_number)
            break;
        buffer_init(&part, segment, buffer_bytes_remaining(&out) - 64, 1);
        int result = connection_flush(connection, &part, route->flush_number);
        switch (result) {
        case 0: {
            segment_header_t header;
            drdp_format_endpoint1(connection_get_src(connection));
            drdp_format_endpoint2(connection_get_dst(connection));
            memset(&header, 0, sizeof(header));
            header.flags = 0;
            header.size = part.pos;
            header.src = connection_get_src(connection);
            header.dst = connection_get_dst(connection);
            if (connection_send_instance_local(connection)) {
                header.flags |= 0x2000;
                if (!connection_has_instance_ack(connection))
                    header.flags |= 0x80000;
                header.dst_instance = connection_get_instance_local(connection);
                if (connection_send_instance_push(connection))
                    header.flags |= 0x4000;
            }
            buffer_append_segment_header(&out, &header);
            buffer_appendm_uns8(&out, (unsigned char *)part.data, part.pos);
            debug |= connection_get_debug(connection);
            vtree_remove(connections, connection);
            connection_recalc_desired_flush_time(connection);
            vtree_insert(connections, connection);
            break;
        }
        case -1:
            vtree_remove(connections, connection);
            connection_recalc_desired_flush_time(connection);
            vtree_insert(connections, connection);
            break;
        case -2:                // no room left
            goto done;
        case -3:                // not connected
            break;
        }
    }

done:
    if (out.pos > start) {
        drdp_crc_send(route->drdp, &remapped, &out, route->simulated, route->fF8, route->fFC);
        if (debug) {
            drdp_get_time(route->drdp);
            drdp_format_addr1(&addr);
            drdp_format_addr2(&remapped);
        }
        bandwidth_send(&route->bandwidth, drdp_get_time(route->drdp), out.pos + 28);
    }
    route->flush_number++;
    if (route->flush_number == -1)
        route->flush_number = 0;
}
