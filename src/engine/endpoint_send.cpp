// srs/endpoint: sending, and an endpoint that is packed up and unpacked again.
#include "drdptypes.h"

typedef int (*compare_t)(const void *a, const void *b);

extern "C" {
void _uassert(const char *expression, const char *filename, int lineno);
void _uassert_set_location(const char *filename, int lineno);
void _uassertf(int right, const char *format, ...);
void *malloc(__SIZE_TYPE__ size);
void free(void *p);
}
void vtree_init(vtree_t *tree, int node_offset, compare_t compare, int key_offset);
void *vtree_lookup(const vtree_t *tree, const void *key);
void vtree_insert(vtree_t *tree, void *item);
void *vtree_remove(vtree_t *tree, void *item);
void *vtree_peek_first(vtree_t *tree);
void *vtree_get_next(vtree_t *tree, void *item);
void vlist_init(vlist_t *list, int link_offset, compare_t compare, int key_offset);
void *vlist_peek_head(vlist_t *list);
void vlist_remove(vlist_t *list, void *item);
void close_set_init(close_set_t *set);
int close_set_insert(close_set_t *set, unsigned long id, unsigned int instance, unsigned int arrival, unsigned int now, const char *filename, int lineno);
int uns64_cmp(const unsigned long *a, const unsigned long *b);
int message_get_vlink_offset(int index);
void message_destroy_buffer(message_t *message, buffer_t *buffer);
unsigned int drdp_get_time(const drdp_t *drdp);
int drdp_get_route(drdp_t *drdp, unsigned long id, route_t **route);
int drdp_get_sw_endpoint_status(drdp_t *drdp, unsigned long id);
void drdp_send_reset_connection(drdp_t *drdp, const segment_header_t *header);
void drdp_connection_insert(drdp_t *drdp, connection_t *connection);
void drdp_connection_remove(connection_t *connection);
void drdp_arrival_remove(drdp_t *drdp, message_t *message);
void drdp_endpoint_destroy(endpoint_t *endpoint);
connection_t *drdp_get_master_connection(drdp_t *drdp);
int drdp_is_hardware_endpoint(unsigned long id);
int drdp_is_software_endpoint(unsigned long id);
char *drdp_format_endpoint1(unsigned long id);
char *drdp_format_endpoint2(unsigned long id);
void route_link_connection(route_t *route, connection_t *connection);
void route_unlink_connection(connection_t *connection);
int connection_create(connection_t **connection, endpoint_t *endpoint, unsigned long dst, unsigned int instance, int open);
void connection_destroy(connection_t *connection);
int connection_send(connection_t *connection, const void *data, int size, int flags);
int connection_is_closed(connection_t *connection);
int connection_is_in_sync(connection_t *connection);
int connection_get_vnode_offset(int index);
int connection_get_key_offset(int index);
unsigned long connection_get_src(const connection_t *connection);
unsigned long connection_get_dst(const connection_t *connection);
endpoint_t *connection_get_endpoint(connection_t *connection);
int connection_has_instance_remote(connection_t *connection);
unsigned int connection_get_instance_remote(connection_t *connection);
unsigned int connection_get_time_last_instance_arrival(const connection_t *connection);
void endpoint_connection_free_arrivals(connection_t *connection);
void endpoint_destroy(endpoint_t *endpoint);
void endpoint_destroy_buffer(endpoint_t *endpoint, buffer_t *buffer);
void buffer_init(buffer_t *buffer, void *data, int size, int flags);
void buffer_append_uns8(buffer_t *buffer, unsigned char value);
void buffer_append_uns64(buffer_t *buffer, unsigned long value);
void buffer_appendm_uns8(buffer_t *buffer, const unsigned char *values, int count);

int drdp_is_client(drdp_t *drdp);
endpoint_t *drdp_find_endpoint(drdp_t *drdp, unsigned long id);
unsigned long drdp_get_route_endpoint(drdp_t *drdp, unsigned long id);
void drdp_validate_send(int size, int message_type);
void drdp_arrival_enqueue(drdp_t *drdp, message_t *message);
void drdp_reconcile_local_endpoints(drdp_t *drdp, endpoint_t *endpoint);
int endpoint_is_closed(endpoint_t *endpoint);
unsigned long endpoint_get_id(const endpoint_t *endpoint);
int endpoint_get_connection(endpoint_t *endpoint, unsigned long id, connection_t **connection);
void endpoint_reconcile_connections(endpoint_t *endpoint, connection_t *connection, endpoint_t *other);
void _endpoint_connection_destroy(connection_t *connection, const char *file, int line);
int connection_send_internal(connection_t *connection, const unsigned char *data, int size, int type);
int connection_create_buffer(connection_t **created, endpoint_t *endpoint, buffer_t *buffer);
void connection_destroy_buffer(connection_t *connection, buffer_t *buffer);
int message_create(message_t **message, endpoint_t *endpoint, connection_t *connection, unsigned long src, unsigned long dst, const void *data, unsigned int size,
                   unsigned char type, unsigned short seqnum, unsigned int time);
int message_create_buffer(message_t **message, endpoint_t *endpoint, connection_t *connection, buffer_t *buffer);
void message_destroy(message_t *message);
connection_t *message_get_connection(message_t *message);
void message_set_connection(message_t *message, connection_t *connection);
unsigned long message_get_src(const message_t *message);
int vtree_get_size(vtree_t *tree);
int vlist_get_size(vlist_t *list);
void vlist_add_tail(vlist_t *list, void *item);
int close_set_create_buffer(close_set_t *set, buffer_t *buffer, unsigned int now);
void close_set_destroy_buffer(close_set_t *set, buffer_t *buffer, unsigned int now);
void buffer_append_uns32(buffer_t *buffer, unsigned int value);
void buffer_append_packed_uns64(buffer_t *buffer, unsigned long value);
void buffer_append_packed_uns32(buffer_t *buffer, unsigned int value);
void buffer_read_uns32(buffer_t *buffer, unsigned int *value);
void buffer_read_packed_uns64(buffer_t *buffer, unsigned long *value);
void buffer_read_packed_uns32(buffer_t *buffer, unsigned int *value);
void buffer_readm_uns8(buffer_t *buffer, unsigned char *values, int count);

static inline unsigned int endpoint_get_time(endpoint_t *endpoint)
{
    return drdp_get_time(endpoint->drdp);
}

static inline void endpoint_connection_insert(endpoint_t *endpoint, connection_t *connection)
{
    vtree_insert(&endpoint->connections, connection);
    drdp_connection_insert(endpoint->drdp, connection);
}

static inline void endpoint_connection_remove(connection_t *connection)
{
    vtree_remove(&connection_get_endpoint(connection)->connections, connection);
    drdp_connection_remove(connection);
}

static inline void endpoint_arrival_remove(endpoint_t *endpoint, message_t *message)
{
    drdp_arrival_remove(endpoint->drdp, message);
    vlist_remove(&endpoint->arrivals, message);
}

// What arrives for a closed connection is forgotten.
static inline void endpoint_arrival_enqueue(endpoint_t *endpoint, message_t *message)
{
    connection_t *connection = message_get_connection(message);
    if (endpoint_is_closed(endpoint) || (connection && connection_is_closed(connection)))
        return message_destroy(message);
    vlist_add_tail(&endpoint->arrivals, message);
    drdp_arrival_enqueue(endpoint->drdp, message);
}

// To an endpoint on this machine directly, to any other one over a connection.
void endpoint_send(endpoint_t *endpoint, unsigned long dst, const void *data, int size, int type)
{
    message_t *message = 0;
    if (!(!endpoint_is_closed(endpoint)))
        _uassert("!endpoint_is_closed( endpoint )", "../drdp/endpoint.cpp", 314);
    drdp_validate_send(size, type);
    if (!drdp_is_client(endpoint->drdp) && drdp_get_route_endpoint(endpoint->drdp, dst) == (unsigned long)-1) {
        message_t *reply;
        buffer_t buffer;
        unsigned char bytes[16];
        buffer_init(&buffer, bytes, sizeof(bytes), 1);
        buffer_append_uns8(&buffer, 22);
        int result = message_create(&reply, endpoint, 0, dst, endpoint_get_id(endpoint), buffer.data, buffer.pos, 249, 0, endpoint_get_time(endpoint));
        if (result == 0)
            endpoint_arrival_enqueue(endpoint, reply);
        return;
    }
    endpoint_t *local = drdp_find_endpoint(endpoint->drdp, dst);
    if (!local) {
        connection_t *connection = 0;
        int result = endpoint_get_connection(endpoint, dst, &connection);
        if (!(result == 0))
            _uassert("result == 0", "../drdp/endpoint.cpp", 365);
        result = connection_send_internal(connection, (const unsigned char *)data, size, type);
        if (!(result == 0))
            _uassert("result == 0", "../drdp/endpoint.cpp", 369);
    } else {
        int result = message_create(&message, local, 0, endpoint_get_id(endpoint), dst, data, size, type, 0, endpoint_get_time(endpoint));
        if (!(result == 0))
            _uassert("result == 0", "../drdp/endpoint.cpp", 387);
        endpoint_arrival_enqueue(local, message);
    }
}

// Into the buffer first, if there is one.
void endpoint_destroy_buffer(endpoint_t *endpoint, buffer_t *buffer)
{
    connection_t *connection;
    message_t *message;
    vtree_t *connections = &endpoint->connections;
    vlist_t *arrivals = &endpoint->arrivals;
    vtree_get_size(connections);
    vlist_get_size(arrivals);
    drdp_format_endpoint1(endpoint->id);
    if (buffer) {
        unsigned long count = vtree_get_size(connections);
        buffer_appendm_uns8(buffer, (const unsigned char *)&endpoint->magic, 4);
        buffer_append_packed_uns64(buffer, endpoint->id);
        buffer_append_uns32(buffer, endpoint->next_instance);
        buffer_append_uns32(buffer, endpoint->flags);
        buffer_append_packed_uns64(buffer, count);
        buffer_append_packed_uns64(buffer, vlist_get_size(arrivals));
        buffer_append_packed_uns32(buffer, endpoint->fA8);
    }
    close_set_destroy_buffer(&endpoint->closed, buffer, drdp_get_time(endpoint->drdp));
    while ((connection = (connection_t *)vtree_peek_first(connections)) != 0) {
        endpoint_connection_remove(connection);
        route_unlink_connection(connection);
        connection_destroy_buffer(connection, buffer);
    }
    if (!endpoint_is_closed(endpoint)) {
        while ((message = (message_t *)vlist_peek_head(arrivals)) != 0) {
            endpoint_arrival_remove(endpoint, message);
            message_destroy_buffer(message, buffer);
        }
    }
    endpoint->magic = *(const magic_t *)"NULL";
    free(endpoint);
}

// What endpoint_destroy_buffer has written.
int endpoint_create_buffer(endpoint_t **out, drdp_t *drdp, buffer_t *buffer)
{
    int result;
    endpoint_t *endpoint = (endpoint_t *)malloc(sizeof(endpoint_t));
    if (!endpoint) {
        result = -2;
    } else {
        unsigned long connection_count;
        unsigned long arrival_count;
        int i;
        endpoint->drdp = drdp;
        endpoint->app = 0;
        endpoint->created = drdp_get_time(drdp);
        vtree_t *connections = &endpoint->connections;
        vtree_init(connections, connection_get_vnode_offset(0), (compare_t)uns64_cmp, connection_get_key_offset(0));
        vlist_t *arrivals = &endpoint->arrivals;
        vlist_init(arrivals, message_get_vlink_offset(0), 0, 0);
        close_set_init(&endpoint->closed);
        buffer_readm_uns8(buffer, (unsigned char *)&endpoint->magic, 4);
        buffer_read_packed_uns64(buffer, &endpoint->id);
        buffer_read_uns32(buffer, &endpoint->next_instance);
        buffer_read_uns32(buffer, (unsigned int *)&endpoint->flags);
        buffer_read_packed_uns64(buffer, &connection_count);
        buffer_read_packed_uns64(buffer, &arrival_count);
        buffer_read_packed_uns32(buffer, (unsigned int *)&endpoint->fA8);
        endpoint->fA8++;
        result = close_set_create_buffer(&endpoint->closed, buffer, drdp_get_time(endpoint->drdp));
        if (result)
            goto done;
        for (i = 0; i < connection_count; i++) {
            connection_t *connection;
            result = connection_create_buffer(&connection, endpoint, buffer);
            if (result)
                goto done;
            endpoint_connection_insert(endpoint, connection);
            endpoint_t *other = drdp_find_endpoint(endpoint->drdp, connection_get_dst(connection));
            if (!other) {
                unsigned long leader = drdp_get_route_endpoint(endpoint->drdp, connection_get_dst(connection));
                if (leader == (unsigned long)-1) {
                    _endpoint_connection_destroy(connection, "../drdp/endpoint.cpp", 1019);
                } else {
                    route_t *route;
                    result = drdp_get_route(endpoint->drdp, leader, &route);
                    if (result)
                        goto done;
                    route_link_connection(route, connection);
                }
            } else {
                endpoint_reconcile_connections(endpoint, connection, other);
            }
        }
        drdp_reconcile_local_endpoints(drdp, endpoint);
        for (i = 0; i < arrival_count; i++) {
            message_t *message;
            result = message_create_buffer(&message, endpoint, 0, buffer);
            if (result)
                goto done;
            unsigned long src = message_get_src(message);
            message_set_connection(message, (connection_t *)vtree_lookup(connections, &src));
            endpoint_arrival_enqueue(endpoint, message);
        }
        *out = endpoint;
        endpoint = 0;
        result = 0;
    }
done:
    if (endpoint)
        endpoint_destroy_buffer(endpoint, 0);
    return result;
}
