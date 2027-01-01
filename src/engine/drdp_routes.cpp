// srs/drdp: routes to endpoints, and what goes to an endpoint's connections.
#include "drdptypes.h"

extern "C" void _uassert(const char *expression, const char *filename, int lineno);
void *vtree_lookup(const vtree_t *tree, const void *key);
void vtree_insert(vtree_t *tree, void *item);
void *vtree_peek_first(vtree_t *tree);
void *vtree_get_next(vtree_t *tree, void *item);
void *vtree_peek_first_in_range(vtree_t *tree, void *from, void *to);
void *vtree_get_next_in_range(vtree_t *tree, void *from, void *to, void *item);
int route_create(route_t **route, drdp_t *drdp, unsigned long id);
void route_link_connection(route_t *route, connection_t *connection);
void route_send_reset_connection(route_t *route, unsigned long src, unsigned long dst, int type, unsigned int src_instance, unsigned int dst_instance);
void route_send_reset_endpoint(route_t *route, unsigned long id);
route_t *connection_get_route(connection_t *connection);
unsigned long connection_get_src(const connection_t *connection);
unsigned long connection_get_dst(const connection_t *connection);
void connection_send(connection_t *connection, const void *data, int size, int flags);
void connection_terminate_reason(connection_t *connection, int now, unsigned char reason);
int drdp_is_hardware_endpoint(unsigned long id);
char *drdp_format_endpoint1(unsigned long id);
unsigned int drdp_get_time(const drdp_t *drdp);
void drdp_arrival_enqueue(drdp_t *drdp, message_t *message);
void drdp_address_to_endpoint(const unsigned char *address, unsigned short port, unsigned short drdp_port, unsigned long *id);
void drdp_append_route_table(route_table_t *table, buffer_t *buffer, unsigned long id);
unsigned long endpoint_get_id(const endpoint_t *endpoint);
int message_create(message_t **message, endpoint_t *endpoint, connection_t *connection, unsigned long src, unsigned long dst, const void *data, unsigned int size, unsigned char type, unsigned short seqnum, unsigned int time);
void buffer_init(buffer_t *buffer, void *data, int size, int flags);
void buffer_append_uns8(buffer_t *buffer, unsigned char value);
char *buffer_get_position_ptr(buffer_t *buffer);
int buffer_bytes_remaining(buffer_t *buffer);

int drdp_get_route(drdp_t *drdp, unsigned long id, route_t **route);

void drdp_re_route_connections_to_endpoint(drdp_t *drdp, unsigned long id, unsigned long to)
{
    route_t *route = 0;
    connection_t *connection = (connection_t *)vtree_peek_first_in_range(&drdp->connections, &id, &id);
    if (connection) {
        int result = drdp_get_route(drdp, to, &route);
        if (!(result == 0))
            _uassert("result == 0", "../drdp/drdp.cpp", 979);
        do {
            if (connection_get_route(connection) != route)
                route_link_connection(route, connection);
            connection = (connection_t *)vtree_get_next_in_range(&drdp->connections, &id, &id, connection);
        } while (connection);
    }
}

int drdp_get_route(drdp_t *drdp, unsigned long id, route_t **route)
{
    int result;
    vtree_t &routes = drdp->routes;
    route_t *found;
    *route = 0;
    found = (route_t *)vtree_lookup(&routes, &id);
    if (!found) {
        result = route_create(&found, drdp, id);
        if (result)
            goto done;
        vtree_insert(&routes, found);
        vtree_insert(&drdp->routeTimes, found);
    }
    *route = found;
    result = 0;
done:
    return result;
}

void drdp_send_reset_connection(drdp_t *drdp, const segment_header_t *header)
{
    route_t *route = 0;
    if (!(header->flags & 0x30000) && drdp_get_route(drdp, header->route, &route) == 0) {
        int type = 0;
        if (header->flags & 0x2000)
            type = 2;
        route_send_reset_connection(route, header->dst, header->src, type, 0, header->dst_instance);
    }
}

void drdp_send_reset_endpoint(drdp_t *drdp, const segment_header_t *header)
{
    route_t *route = 0;
    if (!(header->flags & 0x30000) && drdp_get_route(drdp, header->route, &route) == 0)
        route_send_reset_endpoint(route, header->dst);
}

void drdp_terminate_connections_to_endpoint(drdp_t *drdp, unsigned long id)
{
    drdp_format_endpoint1(id);
    connection_t *connection = (connection_t *)vtree_peek_first_in_range(&drdp->connections, &id, &id);
    while (connection) {
        if (drdp_is_hardware_endpoint(connection_get_src(connection)) || drdp_is_hardware_endpoint(connection_get_dst(connection)))
            connection_terminate_reason(connection, 0, 5);
        connection = (connection_t *)vtree_get_next_in_range(&drdp->connections, &id, &id, connection);
    }
}

int drdp_process_connectionless(drdp_t *drdp, drdp_addr_t *from, buffer_t *buffer)
{
    message_t *message;
    unsigned long src;
    drdp_address_to_endpoint(from->ip, from->port, 0xffff, &src);
    const void *data = buffer_get_position_ptr(buffer);
    int size = buffer_bytes_remaining(buffer);
    int result = message_create(&message, 0, 0, src, -1, data, size, 248, 0, drdp_get_time(drdp));
    if (result)
        return result;
    drdp_arrival_enqueue(drdp, message);
    return 0;
}

void drdp_master_send_route_table(drdp_t *drdp, connection_t *connection)
{
    char data[0x80000];
    buffer_t buffer;
    buffer_init(&buffer, data, sizeof(data), 1);
    buffer_append_uns8(&buffer, 48);
    drdp_append_route_table(&drdp->routeTable, &buffer, endpoint_get_id(drdp->self));
    connection_send(connection, buffer.data, buffer.pos, 249);
}

// -1 if they are too many.
int drdp_get_leader_connections(drdp_t *drdp, connection_t **connections, int size)
{
    int count = 0;
    leader_t *leader = (leader_t *)vtree_peek_first(&drdp->leaders);
    while (leader) {
        connection_t *connection = leader->connection;
        if (connection) {
            if (count == size) {
                count = -1;
                goto done;
            }
            connections[count] = connection;
            count++;
        }
        leader = (leader_t *)vtree_get_next(&drdp->leaders, leader);
    }
done:
    return count;
}
