// srs/drdp: what comes in, and the endpoints of its own.
#include "drdptypes.h"

enum { DRDP_ROLE_MASTER, DRDP_ROLE_LEADER };
enum { MESSAGE_TYPE_SYSTEM = 249, MESSAGE_TYPE_DISCONNECT = 253, MESSAGE_TYPE_CONNECT = 255 };

extern "C" {
void _uassert(const char *expression, const char *filename, int lineno);
int memcmp(const void *a, const void *b, __SIZE_TYPE__ size);
void free(void *p);
void *__wrap_malloc(unsigned int size);
}
void *vlist_peek_head(vlist_t *list);
void *vlist_remove(vlist_t *list, void *item);
void *vtree_lookup(const vtree_t *tree, const void *key);
void vtree_insert(vtree_t *tree, void *item);
void *vtree_remove(vtree_t *tree, void *item);
void *vtree_peek_first(vtree_t *tree);
void *vtree_get_next(vtree_t *tree, void *item);
void *vtree_peek_first_in_range(vtree_t *tree, void *low, void *high);
void *vtree_get_next_in_range(vtree_t *tree, void *low, void *high, void *item);
void buffer_read_uns32(buffer_t *buffer, unsigned int *value);
void buffer_read_uns64(buffer_t *buffer, unsigned long *value);
void buffer_read_packed_uns32(buffer_t *buffer, unsigned int *value);
void buffer_read_packed_uns64(buffer_t *buffer, unsigned long *value);
int usocket_select(usocket_t **sockets, int count, int timeout);
int usocket_recvfrom(usocket_t *socket, void *data, int size, int *received);
endpoint_t *message_get_endpoint(message_t *message);
connection_t *message_get_connection(message_t *message);
void message_set_connection(message_t *message, connection_t *connection);
unsigned char message_get_type(const message_t *message);
unsigned long message_get_src(const message_t *message);
unsigned long message_get_dst(const message_t *message);
void endpoint_arrival_remove(endpoint_t *endpoint, message_t *message);
unsigned long endpoint_get_id(const endpoint_t *endpoint);
int endpoint_create(endpoint_t **endpoint, drdp_t *drdp, unsigned long id);
void endpoint_destroy(endpoint_t *endpoint);
int endpoint_handle_segment(endpoint_t *endpoint, segment_header_t *header, buffer_t *buffer);
unsigned long connection_get_src(const connection_t *connection);
unsigned long connection_get_dst(const connection_t *connection);
void connection_terminate_reason(connection_t *connection, int now, unsigned char reason);
void connection_send_uns8(connection_t *connection, unsigned char value);
void _endpoint_connection_destroy(connection_t *connection, const char *file, int line);
void drdp_process_system_message(drdp_t *drdp, message_t *message);
bool drdp_is_software_endpoint(unsigned long id);
bool drdp_is_hardware_endpoint(unsigned long id);
void drdp_assign_endpoint_block_master(drdp_t *drdp);
void drdp_handle_segment_endpoint_not_local(drdp_t *drdp, segment_header_t *header, buffer_t *buffer);
void buffer_read_uns8(buffer_t *buffer, unsigned char *value);
void vtree_free(vtree_t *tree);
void vtree_init(vtree_t *tree, int node, int (*compare)(const void *, const void *), int key);
int rte_get_vnode_offset(int which);
int rte_get_key_offset(int which);
int uns64_range_t_cmp(const uns64_range_t *a, const uns64_range_t *b);
void route_table_update(route_table_t *table, unsigned long id, unsigned long route);
int drdp_get_route(drdp_t *drdp, unsigned long id, route_t **route);
route_t *connection_get_route(connection_t *connection);
void route_link_connection(route_t *route, connection_t *connection);
char *drdp_format_endpoint1(unsigned long id);
char *drdp_format_endpoint2(unsigned long id);
char *drdp_format_endpoint3(unsigned long id);
char *drdp_format_endpoint4(unsigned long id);

inline int drdp_is_valid(const drdp_t *drdp)
{
    return memcmp(&drdp->magic, "DRDP", 4) == 0;
}

int drdp_endpoint_create(drdp_t *drdp, endpoint_t **out)
{
    endpoint_t *endpoint = 0;
    int result;
    if (!(drdp->endpoint_block[0].remaining > 0 || drdp->endpoint_block[1].remaining > 0))
        _uassert("drdp->endpoint_block[0].remaining > 0 || drdp->endpoint_block[1].remaining > 0", "../drdp/drdp.cpp", 604);
    if (drdp->endpoint_block[0].remaining == 0 && drdp->endpoint_block[1].remaining == 0) {
        result = -1;
    } else {
        // The one that is used up first.
        int block;
        if (drdp->endpoint_block[1].remaining == 0 || (drdp->endpoint_block[0].remaining != 0 && drdp->endpoint_block[1].remaining >= drdp->endpoint_block[0].remaining))
            block = 0;
        else
            block = 1;
        result = endpoint_create(&endpoint, drdp, drdp->endpoint_block[block].next);
        if (result == 0) {
            vtree_insert(&drdp->endpoints, endpoint);
            drdp->endpoint_block[block].next++;
            if (--drdp->endpoint_block[block].remaining == 0) {
                if (drdp->role == DRDP_ROLE_MASTER) {
                    drdp_assign_endpoint_block_master(drdp);
                } else {
                    if (!(drdp->role == DRDP_ROLE_LEADER))
                        _uassert("drdp->role == DRDP_ROLE_LEADER", "../drdp/drdp.cpp", 650);
                    connection_send_uns8(drdp->leader, 32);
                }
            }
            *out = endpoint;
            endpoint = 0;
            result = 0;
        }
    }
    if (endpoint)
        endpoint_destroy(endpoint);
    return result;
}

inline void segment_header_read(segment_header_t *header, buffer_t *buffer, unsigned long from, unsigned long self)
{
    buffer_read_packed_uns32(buffer, &header->flags);
    header->size = header->flags & 0x7FF;
    header->flags &= ~0x7FF;
    if (header->flags & 0x2000)
        buffer_read_uns32(buffer, &header->dst_instance);
    if (header->flags & 0x40000)
        buffer_read_uns32(buffer, &header->src_instance);
    if (header->flags & 0x8000)
        buffer_read_uns64(buffer, &header->route);
    else
        header->route = from;
    if (header->flags & 0x1000)
        header->src = header->route;
    else
        buffer_read_packed_uns64(buffer, &header->src);
    if (header->flags & 0x800)
        buffer_read_packed_uns64(buffer, &header->dst);
    else
        header->dst = self;
}

int drdp_handle_segment(drdp_t *drdp, buffer_t *buffer, unsigned long from)
{
    segment_header_t header;
    segment_header_read(&header, buffer, from, endpoint_get_id(drdp->self));
    if (header.flags & 0x20000) {
        drdp_format_endpoint1(header.src);
        unsigned long id = header.src;
        drdp_format_endpoint1(id);
        connection_t *connection = (connection_t *)vtree_peek_first_in_range(&drdp->connections, &id, &id);
        while (connection) {
            if (drdp_is_hardware_endpoint(connection_get_src(connection)) || drdp_is_hardware_endpoint(connection_get_dst(connection)))
                connection_terminate_reason(connection, 0, 5);
            connection = (connection_t *)vtree_get_next_in_range(&drdp->connections, &id, &id, connection);
        }
        return 0;
    }
    endpoint_t *endpoint = (endpoint_t *)vtree_lookup(&drdp->endpoints, &header.dst);
    if (!endpoint) {
        drdp_handle_segment_endpoint_not_local(drdp, &header, buffer);
    } else {
        if (header.flags & 0x8000) {
            drdp_format_endpoint1(header.src);
            drdp_format_endpoint2(header.dst);
            drdp_format_endpoint3(from);
            drdp_format_endpoint4(header.route);
        }
        int result = endpoint_handle_segment(endpoint, &header, buffer);
        if (result)
            return result;
    }
    return 0;
}

int drdp_receive_packet(drdp_t *drdp, void *data, int size, int *received, int timeout)
{
    if (!(drdp_is_valid(drdp)))
        _uassert("drdp_is_valid( drdp )", "../drdp/drdp.cpp", 1572);
    drdp->f1C0 = drdp->now;
    int result;
    if (timeout == 0 || (result = usocket_select(drdp->sockets, drdp->socketCount, timeout)) == 0) {
        int i;
        for (i = 0; i < drdp->socketCount; i++) {
            do {
                result = usocket_recvfrom(drdp->sockets[drdp->socket], data, size, received);
            } while (result == -6);
            if (result == 0) {
                drdp->received += *received;
                break;
            }
            drdp->socket++;
            drdp->socket %= drdp->socketCount;
        }
        result = i == drdp->socketCount ? -1 : 0;
    }
    return result;
}

void drdp_invalidate_all_endpoints_owned_by_leader(drdp_t *drdp, unsigned long leader)
{
    route_entry_t *entry = (route_entry_t *)vtree_peek_first(&drdp->routeTable.entries);
    while (entry) {
        route_entry_t *next = (route_entry_t *)vtree_get_next(&drdp->routeTable.entries, entry);
        if (entry->leader == leader) {
            uns64_range_t *range = &entry->range;
            connection_t *connection = (connection_t *)vtree_peek_first_in_range(&drdp->connections, &range->first, &range->last);
            while (connection) {
                connection_get_dst(connection);
                connection_t *other = (connection_t *)vtree_get_next_in_range(&drdp->connections, &range->first, &range->last, connection);
                _endpoint_connection_destroy(connection, "../drdp/drdp.cpp", 2011);
                connection = other;
            }
            if (drdp->endpointRemoveCallback) {
                for (unsigned long id = range->first; id <= range->last; id++)
                    drdp->endpointRemoveCallback(drdp, id);
            }
            vtree_remove(&drdp->routeTable.entries, entry);
            free(entry);
        }
        entry = next;
    }
}

message_t *drdp_receive(drdp_t *drdp)
{
    if (!(drdp_is_valid(drdp)))
        _uassert("drdp_is_valid( drdp )", "../drdp/drdp.cpp", 2983);
    message_t *message = (message_t *)vlist_peek_head(&drdp->arrivals);
    if (message) {
        endpoint_t *endpoint = message_get_endpoint(message);
        if (!endpoint)
            vlist_remove(&drdp->arrivals, message);
        else
            endpoint_arrival_remove(endpoint, message);
        if (message_get_type(message) == MESSAGE_TYPE_SYSTEM)
            drdp_process_system_message(drdp, message);
        if (drdp_is_software_endpoint(message_get_src(message)) && drdp_is_software_endpoint(message_get_dst(message))) {
            if (!(message_get_type(message) != MESSAGE_TYPE_CONNECT && message_get_type(message) != MESSAGE_TYPE_DISCONNECT))
                _uassert("message_get_type( message ) != MESSAGE_TYPE_CONNECT && message_get_type( message ) != MESSAGE_TYPE_DISCONNECT", "../drdp/drdp.cpp", 3016);
            message_set_connection(message, 0);
        }
        if (message) {
            message_get_connection(message);
            message_get_endpoint(message);
        }
    }
    return message;
}

// The table that the leader sends: how many ranges, and for each the distance from the last one and whose it is.
void drdp_slave_read_route_table(buffer_t *buffer, route_table_t *table, unsigned long leader)
{
    unsigned long count;
    unsigned char own;
    unsigned long last = 0;
    buffer_read_uns64(buffer, &table->range.first);
    buffer_read_uns64(buffer, &table->range.last);
    vtree_free(&table->entries);
    vtree_init(&table->entries, rte_get_vnode_offset(0), (int (*)(const void *, const void *))uns64_range_t_cmp, rte_get_key_offset(0));
    buffer_read_packed_uns64(buffer, &count);
    vtree_peek_first(&table->entries);
    for (unsigned long i = 0; i < count; i++) {
        route_entry_t *entry = (route_entry_t *)__wrap_malloc(sizeof(route_entry_t));
        buffer_read_packed_uns64(buffer, &entry->range.first);
        entry->range.first += last;
        last = entry->range.first;
        buffer_read_packed_uns64(buffer, &entry->range.last);
        entry->range.last += last;
        last = entry->range.last;
        buffer_read_uns8(buffer, &own);
        if (own)
            entry->leader = leader;
        else
            buffer_read_uns64(buffer, &entry->leader);
        vtree_insert(&table->entries, entry);
    }
}

static inline void drdp_destroy_connections(drdp_t *drdp, unsigned long id)
{
    vtree_t *connections = &drdp->connections;
    drdp_format_endpoint1(id);
    connection_t *connection = (connection_t *)vtree_peek_first_in_range(connections, &id, &id);
    while (connection) {
        connection_t *next = (connection_t *)vtree_get_next_in_range(connections, &id, &id, connection);
        _endpoint_connection_destroy(connection, "../drdp/drdp.cpp", 1950);
        connection = next;
    }
}

static inline void drdp_re_route_connections(drdp_t *drdp, unsigned long id, unsigned long to)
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

void drdp_handle_endpoint_info(drdp_t *drdp, unsigned long id, unsigned long to)
{
    route_table_update(&drdp->routeTable, id, to);
    if (to == -1UL) {
        drdp_destroy_connections(drdp, id);
        if (drdp->endpointRemoveCallback)
            drdp->endpointRemoveCallback(drdp, id);
    } else {
        drdp_re_route_connections(drdp, id, to);
    }
}

void drdp_validate_send(int size, int message_type)
{
    if (!(0 <= message_type && message_type < 256))
        _uassert("0 <= message_type && message_type < 256", "../drdp/drdp.cpp", 3636);
    switch (message_type) {
    case 249:
    case 251:
        if (!(size <= 0x80000))
            _uassert("size <= DRDP_SEND_SIZE_MAX_GUARANTEED", "../drdp/drdp.cpp", 3641);
        break;
    case 252:
        if (!(size <= 1300))
            _uassert("size <= DRDP_SEND_SIZE_MAX_BEST_EFFORT", "../drdp/drdp.cpp", 3644);
        break;
    case 250:
        if (!(!"application error: cannot send MESSAGE_TYPE_FRAGMENT"))
            _uassert("!\"application error: cannot send MESSAGE_TYPE_FRAGMENT\"", "../drdp/drdp.cpp", 3647);
        break;
    default:
        if (!(size <= 1300))
            _uassert("size <= DRDP_SEND_SIZE_MAX_STATE", "../drdp/drdp.cpp", 3650);
        break;
    }
}
