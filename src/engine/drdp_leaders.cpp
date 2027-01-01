// srs/drdp: masters and leaders, the endpoints they give out, and who has to hear of it.
#include "drdptypes.h"
#include "drdp.h"

struct vtree_t;
struct route_table_t;
struct bandwidth_t;
class usocket_t;
class route_t;

typedef void (*connection_callback_t)(drdp_t *drdp, connection_t *connection);
typedef void (*endpoint_callback_t)(drdp_t *drdp, unsigned long id);

extern "C" {
void _uassert(const char *expression, const char *filename, int lineno);
void *malloc(__SIZE_TYPE__ size);
void *memcpy(void *to, const void *from, __SIZE_TYPE__ size);
void *memset(void *p, int c, __SIZE_TYPE__ size);
}
int vtree_get_size(vtree_t *tree);
void *vtree_peek_first(vtree_t *tree);
void *vtree_get_next(vtree_t *tree, void *item);
void *vtree_peek_first_in_range(vtree_t *tree, void *from, void *to);
void *vtree_get_next_in_range(vtree_t *tree, void *from, void *to, void *item);
void *vtree_remove(vtree_t *tree, void *item);
void buffer_init(buffer_t *buffer, void *data, int size, int flags);
void buffer_append_uns8(buffer_t *buffer, unsigned char value);
void buffer_append_uns64(buffer_t *buffer, unsigned long value);
void buffer_append_packed_uns64(buffer_t *buffer, unsigned long value);
void buffer_appendm_uns8(buffer_t *buffer, const unsigned char *values, int count);
void connection_send(connection_t *connection, const void *data, int size, int flags);
void connection_send_uns8_uns64(connection_t *connection, unsigned char value, unsigned long a);
int connection_send_uns8_uns64_uns64(connection_t *connection, unsigned char value, unsigned long a, unsigned long b);
int connection_open(connection_t **connection, endpoint_t *endpoint, unsigned long to);
void connection_set_bps_limit(connection_t *connection, int limit);
unsigned long connection_get_dst(const connection_t *connection);
void _endpoint_connection_destroy(connection_t *connection, const char *filename, int lineno);
void endpoint_destroy(endpoint_t *endpoint);
drdp_t *endpoint_get_drdp(endpoint_t *endpoint);
unsigned long endpoint_get_id(const endpoint_t *endpoint);
void route_table_update(route_table_t *table, unsigned long id, unsigned long leader);
int route_table_update_block(route_table_t *table, unsigned long first, unsigned long leader);
int route_table_find(route_table_t *table, unsigned long id, unsigned long *leader);
void route_terminate(route_t *route, unsigned char reason);
int usocket_sendto_addr(usocket_t *socket, const ipaddress_t *address, const void *data, int size, int a, int b, int c);
void bandwidth_send(bandwidth_t *bandwidth, unsigned int now, int size);
char *drdp_format_endpoint1(unsigned long id);
int drdp_is_hardware_endpoint(unsigned long id);
void drdp_address_to_endpoint(const unsigned char *ip, unsigned short port, unsigned short drdp_port, unsigned long *id);
void drdp_destroy(drdp_t *drdp);
int drdp_create_addr(drdp_t **drdp, const drdp_addr_t *address, int role, unsigned int time, bool reuse, void *data, connection_callback_t added,
                     connection_callback_t removed, endpoint_callback_t endpoint_removed, int a, int b);

// The table as differences from one number to the next.
void drdp_append_route_table(route_table_t *table, buffer_t *buffer, unsigned long self)
{
    vtree_t &entries = table->entries;
    unsigned long last = 0;
    if (!(vtree_get_size(&entries) != 0))
        _uassert("rt_get_size( &route_table->entries ) != 0", "../drdp/drdp.cpp", 2073);
    buffer_append_uns64(buffer, table->range.first);
    buffer_append_uns64(buffer, table->range.last);
    buffer_append_packed_uns64(buffer, vtree_get_size(&entries));
    for (route_entry_t *entry = (route_entry_t *)vtree_peek_first(&entries); entry; entry = (route_entry_t *)vtree_get_next(&entries, entry)) {
        buffer_append_packed_uns64(buffer, entry->range.first - last);
        last = entry->range.first;
        buffer_append_packed_uns64(buffer, entry->range.last - last);
        last = entry->range.last;
        int own = self == entry->leader;
        buffer_append_uns8(buffer, own);
        if (!own)
            buffer_append_uns64(buffer, entry->leader);
    }
}

static void drdp_destroy_connections(drdp_t *drdp, unsigned long id)
{
    vtree_t &connections = drdp->connections;
    drdp_format_endpoint1(id);
    connection_t *connection = (connection_t *)vtree_peek_first_in_range(&connections, &id, &id);
    while (connection) {
        connection_t *next = (connection_t *)vtree_get_next_in_range(&connections, &id, &id, connection);
        _endpoint_connection_destroy(connection, "../drdp/drdp.cpp", 1950);
        connection = next;
    }
}

void drdp_handle_endpoint_destroyed(drdp_t *drdp, unsigned long id, unsigned long from)
{
    vtree_t &leaders = drdp->leaders;
    for (leader_t *leader = (leader_t *)vtree_peek_first(&leaders); leader; leader = (leader_t *)vtree_get_next(&leaders, leader)) {
        if (from != leader->id)
            connection_send_uns8_uns64_uns64(leader->connection, 19, id, -1);
    }
    route_table_update(&drdp->routeTable, id, -1);
    drdp_destroy_connections(drdp, id);
    if (drdp->endpointRemoveCallback)
        drdp->endpointRemoveCallback(drdp, id);
}

// The same data to many, without a connection.
void drdp_send_addr(drdp_t *drdp, const drdp_addr_t *addresses, int count, const void *data, int size)
{
    int packet_size = size + 2;
    char packet[packet_size];
    ipaddress_t address;
    memset(packet, 0xFF, 2);
    memcpy(packet + 2, data, size);
    for (int i = 0; i < count; i++) {
        *(ipaddr4_t *)address.ip = *(const ipaddr4_t *)addresses[i].ip;
        address.port = addresses[i].port;
        drdp->bytes_sent += size;
        if (!drdp->simulated)
            usocket_sendto_addr(drdp->sockets[0], &address, packet, packet_size, 0, 0, 0);
        bandwidth_send(&drdp->bandwidth, drdp->now, size + 30);
    }
}

void drdp_assign_endpoint_block(drdp_t *drdp, connection_t *connection)
{
    if (!((drdp->endpoint_block[1].next & (2048 - 1)) == 0))
        _uassert("( drdp->endpoint_block[1].next & ( ENDPOINT_BLOCK_SIZE-1 ) ) == 0", "../drdp/drdp.cpp", 221);
    if (!(drdp->endpoint_block[1].remaining >= 2048))
        _uassert("drdp->endpoint_block[1].remaining >= ENDPOINT_BLOCK_SIZE", "../drdp/drdp.cpp", 222);
    route_table_update_block(&drdp->routeTable, drdp->endpoint_block[1].next, connection_get_dst(connection));
    connection_send_uns8_uns64(connection, 33, drdp->endpoint_block[1].next);
    drdp->endpoint_block[1].next += 2048;
    drdp->endpoint_block[1].remaining -= 2048;
}

int drdp_create_master(drdp_t **drdp, const drdp_addr_t *address, unsigned int time, bool reuse, void *data, connection_callback_t added,
                       connection_callback_t removed, endpoint_callback_t endpoint_removed, const void *info, int info_size)
{
    drdp_t *created = 0;
    int result = drdp_create_addr(&created, address, 0, time, reuse, data, added, removed, endpoint_removed, 2 * 1024 * 1024, 65000);
    if (result == 0) {
        if (info_size > 0) {
            result = -1;
            created->info = malloc(info_size);
            if (!created->info)
                goto done;
            created->info_size = info_size;
            memcpy(created->info, info, info_size);
        }
        *drdp = created;
        created = 0;
        result = 0;
    }
done:
    if (created)
        drdp_destroy(created);
    return result;
}

int drdp_create_leader(drdp_t **drdp, const drdp_addr_t *address, const drdp_addr_t *master, unsigned int time, bool reuse, void *data,
                       connection_callback_t added, connection_callback_t removed, endpoint_callback_t endpoint_removed, const void *info, int info_size)
{
    unsigned long id;
    buffer_t buffer;
    drdp_t *created = 0;
    int result = -8;
    if (master->ip[0]) {
        result = drdp_create_addr(&created, address, 1, time, reuse, data, added, removed, endpoint_removed, 2 * 1024 * 1024, 65000);
        if (result == 0) {
            drdp_address_to_endpoint(master->ip, master->port, 0xFFFE, &id);
            result = connection_open(&created->leader, created->self, id);
            if (result == 0) {
                connection_set_bps_limit(created->leader, 2 * 1024 * 1024);
                buffer_append_uns8(&buffer, 7);
                buffer_appendm_uns8(&buffer, (const unsigned char *)info, info_size);
                connection_send(created->leader, buffer.data, buffer.pos, 249);
                *drdp = created;
                created = 0;
            }
        }
    }
    if (created)
        drdp_destroy(created);
    return result;
}

void drdp_endpoint_destroy(endpoint_t *endpoint)
{
    drdp_t *drdp = endpoint_get_drdp(endpoint);
    route_table_update(&drdp->routeTable, endpoint_get_id(endpoint), -1);
    if (drdp->endpointRemoveCallback)
        drdp->endpointRemoveCallback(drdp, endpoint_get_id(endpoint));
    connection_send_uns8_uns64(drdp->leader, 21, endpoint_get_id(endpoint));
    vtree_remove(&drdp->endpoints, endpoint);
    endpoint_destroy(endpoint);
}

void drdp_route_terminate(drdp_t *drdp, drdp_addr_t *address, unsigned char reason)
{
    unsigned long first;
    unsigned long last;
    drdp_address_to_endpoint(address->ip, address->port, 0, &first);
    drdp_address_to_endpoint(address->ip, address->port, 0xFFFF, &last);
    vtree_t &routes = drdp->routes;
    route_t *route = (route_t *)vtree_peek_first_in_range(&routes, &first, &last);
    while (route) {
        route_terminate(route, reason);
        route = (route_t *)vtree_get_next_in_range(&routes, &first, &last, route);
    }
}

// The leader that is responsible for an endpoint; -1 for this one.
unsigned long drdp_get_route_endpoint(drdp_t *drdp, unsigned long id)
{
    unsigned long leader = -1;
    if (drdp_is_hardware_endpoint(id)) {
        leader = id;
    } else {
        if (!(drdp->role != 2))
            _uassert("drdp->role != DRDP_ROLE_CLIENT", "../drdp/drdp.cpp", 1787);
        if (route_table_find(&drdp->routeTable, id, &leader) == -1) {
            if (drdp->role == 0)
                leader = -1;
            else
                leader = connection_get_dst(drdp->leader);
        }
    }
    if (endpoint_get_id(drdp->self) == leader)
        leader = connection_get_dst(drdp->leader);
    return leader;
}

void drdp_invalidate_range(drdp_t *drdp, uns64_range_t *range)
{
    vtree_t &connections = drdp->connections;
    connection_t *connection = (connection_t *)vtree_peek_first_in_range(&connections, &range->first, &range->last);
    while (connection) {
        connection_get_dst(connection);
        connection_t *next = (connection_t *)vtree_get_next_in_range(&connections, &range->first, &range->last, connection);
        _endpoint_connection_destroy(connection, "../drdp/drdp.cpp", 2011);
        connection = next;
    }
    if (drdp->endpointRemoveCallback) {
        for (unsigned long id = range->first; id <= range->last; id++)
            drdp->endpointRemoveCallback(drdp, id);
    }
}
