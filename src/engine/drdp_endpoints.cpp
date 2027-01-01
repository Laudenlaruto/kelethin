// srs/drdp: looking after endpoints and leaders.
#include "drdptypes.h"

extern "C" {
void *malloc(__SIZE_TYPE__ size);
int memcmp(const void *a, const void *b, __SIZE_TYPE__ size);
}
void *vtree_lookup(const vtree_t *tree, const void *key);
void vtree_insert(vtree_t *tree, void *item);
void *vtree_remove(vtree_t *tree, void *item);
void *vtree_peek_first(vtree_t *tree);
void *vtree_get_next(vtree_t *tree, void *item);
void *vtree_peek_first_in_range(vtree_t *tree, void *from, void *to);
void *vtree_get_next_in_range(vtree_t *tree, void *from, void *to, void *item);
void *vlist_peek_head(vlist_t *list);
void *vlist_get_next(vlist_t *list, void *item);
void vlist_remove(vlist_t *list, void *item);
void route_recalc_desired_flush_time(route_t *route);
char *drdp_format_endpoint1(unsigned long id);
void drdp_format_endpoint(char *text, unsigned long id);
unsigned int drdp_crc(unsigned int start, const char *data, unsigned int size);
unsigned int drdp_crc_table_lookup(unsigned int crc, int version);
void buffer_read_uns32(buffer_t *buffer, unsigned int *value);
unsigned long endpoint_get_id(const endpoint_t *endpoint);
int endpoint_transfer(endpoint_t *endpoint, unsigned long id, const void *data, int size);
void endpoint_reconcile_connections(endpoint_t *endpoint, connection_t *connection, endpoint_t *other);
endpoint_t *connection_get_endpoint(connection_t *connection);
unsigned long connection_get_dst(const connection_t *connection);
int connection_is_in_sync(connection_t *connection);
void connection_send_uns8_uns64_uns64(connection_t *connection, unsigned char a, unsigned long b, unsigned long c);
void _endpoint_connection_destroy(connection_t *connection, const char *file, int line);
connection_t *message_get_connection(message_t *message);
void message_destroy_buffer(message_t *message, buffer_t *buffer);
void drdp_arrival_remove(drdp_t *drdp, message_t *message);
int drdp_is_software_endpoint(unsigned long id);

int drdp_has_endpoint(const drdp_t *drdp, const endpoint_t *endpoint);

struct routes_by_desired_flush_time_t;

void routes_by_desired_flush_time_resort(routes_by_desired_flush_time_t *routes, route_t *route)
{
    vtree_remove((vtree_t *)routes, route);
    route_recalc_desired_flush_time(route);
    vtree_insert((vtree_t *)routes, route);
}

// The checksum at the end of a packet is mixed with the protocol's version; it is taken off.
int drdp_consume_crc_get_protocol_version(buffer_t *buffer)
{
    unsigned int crc;
    if (buffer->size < 4)
        return -1;
    int pos = buffer->pos;
    buffer->pos = buffer->size - 4;
    buffer_read_uns32(buffer, &crc);
    buffer->pos = pos;
    buffer->size -= 4;
    return drdp_crc_table_lookup(crc ^ drdp_crc(0, buffer->data, buffer->size), 2);
}

void drdp_close_connections_to_endpoint(drdp_t *drdp, unsigned long id)
{
    drdp_format_endpoint1(id);
    connection_t *next;
    for (connection_t *connection = (connection_t *)vtree_peek_first_in_range(&drdp->connections, &id, &id); connection; connection = next) {
        next = (connection_t *)vtree_get_next_in_range(&drdp->connections, &id, &id, connection);
        _endpoint_connection_destroy(connection, "../drdp/drdp.cpp", 1950);
    }
}

void drdp_reconcile_local_endpoints(drdp_t *drdp, endpoint_t *endpoint)
{
    connection_t *connection;
    unsigned long id = endpoint_get_id(endpoint);
    while ((connection = (connection_t *)vtree_peek_first_in_range(&drdp->connections, &id, &id)))
        endpoint_reconcile_connections(connection_get_endpoint(connection), connection, endpoint);
}

int drdp_leader_add_internal(drdp_t *drdp, unsigned long block, connection_t *connection)
{
    leader_t *leader = (leader_t *)malloc(sizeof(leader_t));
    if (!leader)
        return -2;
    leader->id = block;
    leader->connection = connection;
    if (connection)
        drdp->leaderSetCallback(drdp, connection);
    vtree_insert(&drdp->leaders, leader);
    return 0;
}

void drdp_handle_block_received(drdp_t *drdp, unsigned long id, unsigned long block)
{
    for (leader_t *leader = (leader_t *)vtree_peek_first(&drdp->leaders); leader; leader = (leader_t *)vtree_get_next(&drdp->leaders, leader)) {
        if (block != leader->id)
            connection_send_uns8_uns64_uns64(leader->connection, 35, id, block);
    }
}

int endpoint_connection_get_arrival_count(connection_t *connection)
{
    int count = 0;
    vlist_t &arrivals = connection_get_endpoint(connection)->arrivals;
    message_t *next;
    for (message_t *message = (message_t *)vlist_peek_head(&arrivals); message; message = next) {
        next = (message_t *)vlist_get_next(&arrivals, message);
        if (message_get_connection(message) == connection)
            count++;
    }
    return count;
}

inline int endpoint_is_valid(const endpoint_t *endpoint)
{
    int valid = memcmp(&endpoint->magic, "ENDPOINT", 4) == 0;
    if (valid)
        valid = drdp_has_endpoint(endpoint->drdp, endpoint) != 0;
    return valid;
}

int endpoint_has_connection(const endpoint_t *endpoint, const connection_t *connection)
{
    unsigned long id = connection_get_dst(connection);
    int found = endpoint_is_valid(endpoint);
    if (found)
        found = connection == vtree_lookup(&endpoint->connections, &id);
    return found;
}

void endpoint_free_arrivals(endpoint_t *endpoint, buffer_t *buffer)
{
    message_t *message;
    while ((message = (message_t *)vlist_peek_head(&endpoint->arrivals))) {
        drdp_arrival_remove(endpoint->drdp, message);
        vlist_remove(&endpoint->arrivals, message);
        message_destroy_buffer(message, buffer);
    }
}

connection_t *endpoint_find_connection(endpoint_t *endpoint, unsigned long id)
{
    connection_t *connection = (connection_t *)vtree_lookup(&endpoint->connections, &id);
    if (!connection)
        return 0;
    if (drdp_is_software_endpoint(endpoint->id) && drdp_is_software_endpoint(id))
        return 0;
    return connection;
}

int drdp_has_endpoint(const drdp_t *drdp, const endpoint_t *endpoint)
{
    unsigned long id = endpoint_get_id(endpoint);
    int found = memcmp(&drdp->magic, "DRDP", 4) == 0;
    if (found)
        found = endpoint == vtree_lookup(&drdp->endpoints, &id);
    return found;
}
