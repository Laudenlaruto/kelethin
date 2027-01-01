// srs/endpoint: making and closing endpoints and their connections.
#include "drdptypes.h"

typedef int (*compare_t)(const void *a, const void *b);

extern "C" {
void _uassert(const char *expression, const char *filename, int lineno);
void _uassert_set_location(const char *filename, int lineno);
void _uassertf(int right, const char *format, ...);
void *malloc(__SIZE_TYPE__ size);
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

int endpoint_create(endpoint_t **endpoint, drdp_t *drdp, unsigned long id)
{
    int result;
    endpoint_t *created = (endpoint_t *)malloc(sizeof(endpoint_t));
    vtree_t *connections = &created->connections;
    vlist_t *arrivals = &created->arrivals;
    if (!created) {
        result = -2;
    } else {
        created->magic = *(const magic_t *)"ENDPOINT";
        created->drdp = drdp;
        created->id = id;
        created->app = 0;
        created->next_instance = drdp_get_time(drdp);
        created->flags = 0;
        created->fA8 = 0;
        created->created = drdp_get_time(created->drdp);
        vtree_init(connections, connection_get_vnode_offset(0), (compare_t)uns64_cmp, connection_get_key_offset(0));
        vlist_init(arrivals, message_get_vlink_offset(0), 0, 0);
        close_set_init(&created->closed);
        *endpoint = created;
        created = 0;
        result = 0;
    }
    if (created)
        endpoint_destroy(created);
    return result;
}

static inline void endpoint_connection_insert(endpoint_t *endpoint, connection_t *connection)
{
    vtree_insert(&endpoint->connections, connection);
    drdp_connection_insert(endpoint->drdp, connection);
}

int endpoint_connection_create(endpoint_t *endpoint, connection_t **connection, unsigned long dst, unsigned long route_id, unsigned int instance, int open)
{
    int result;
    connection_t *created = 0;
    route_t *route;
    if (route_id == (unsigned long)-1) {
        result = -1;
        goto done;
    }
    if (vtree_lookup(&endpoint->connections, &dst)) {
        result = -1;
        goto done;
    }
    result = drdp_get_route(endpoint->drdp, route_id, &route);
    if (result)
        goto done;
    result = connection_create(&created, endpoint, dst, instance, open & 3);
    if (result)
        goto done;
    endpoint_connection_insert(endpoint, created);
    route_link_connection(route, created);
    drdp_format_endpoint1(connection_get_src(created));
    drdp_format_endpoint2(connection_get_dst(created));
    *connection = created;
    created = 0;
done:
    if (created)
        connection_destroy(created);
    return result;
}

void endpoint_send_reset_connection(endpoint_t *endpoint, const segment_header_t *segment_header)
{
    if (drdp_is_hardware_endpoint(segment_header->src) || drdp_is_hardware_endpoint(segment_header->dst)) {
        drdp_send_reset_connection(endpoint->drdp, segment_header);
        return;
    }
    int status = drdp_get_sw_endpoint_status(endpoint->drdp, segment_header->src);
    if (!(drdp_is_software_endpoint(segment_header->src) && drdp_is_software_endpoint(segment_header->dst)))
        _uassert("drdp_is_software_endpoint( segment_header->src ) && drdp_is_software_endpoint( segment_header->dst )", "../drdp/endpoint.cpp", 432);
    switch (status) {
    case 0:
    case 1:
        return;
    case 2:
        if (!(segment_header->flags & 0x8000))
            _uassert("segment_header->flags & SEGMENT_HEADER_SRC_ADDR", "../drdp/endpoint.cpp", 446);
        return;
    }
}

void _endpoint_connection_destroy(connection_t *connection, const char *filename, int lineno)
{
    endpoint_t *endpoint = connection_get_endpoint(connection);
    vtree_remove(&connection_get_endpoint(connection)->connections, connection);
    drdp_connection_remove(connection);
    route_unlink_connection(connection);
    if (!connection_is_closed(connection))
        endpoint_connection_free_arrivals(connection);
    drdp_format_endpoint1(connection_get_src(connection));
    drdp_format_endpoint2(connection_get_dst(connection));
    if (connection_has_instance_remote(connection)) {
        unsigned long dst = connection_get_dst(connection);
        unsigned int instance = connection_get_instance_remote(connection);
        unsigned int arrival = connection_get_time_last_instance_arrival(connection);
        unsigned int now = drdp_get_time(endpoint->drdp);
        int result = close_set_insert(&endpoint->closed, dst, instance, arrival, now, filename, lineno);
        if (!(result == 0))
            _uassert("result == 0", "../drdp/endpoint.cpp", 769);
    }
    connection_destroy(connection);
}

void endpoint_transfer(endpoint_t *endpoint, unsigned long to, const void *data, int size)
{
    buffer_t buffer;
    char packet[0x80000];
    connection_t *master = drdp_get_master_connection(endpoint->drdp);
    buffer_init(&buffer, packet, sizeof(packet), 1);
    buffer_append_uns8(&buffer, 17);
    buffer_append_uns64(&buffer, endpoint->id);
    buffer_append_uns64(&buffer, to);
    buffer_append_uns64(&buffer, size);
    buffer_appendm_uns8(&buffer, (const unsigned char *)data, size);
    endpoint_destroy_buffer(endpoint, &buffer);
    _uassert_set_location("../drdp/endpoint.cpp", 1119);
    _uassertf(!buffer.error, "endpoint_transfer: buffer overflow");
    connection_send(master, buffer.data, buffer.pos, 249);
}

int endpoint_is_in_sync_internal(endpoint_t *endpoint)
{
    for (connection_t *connection = (connection_t *)vtree_peek_first(&endpoint->connections); connection;
         connection = (connection_t *)vtree_get_next(&endpoint->connections, connection)) {
        if (!connection_is_in_sync(connection))
            return 0;
    }
    return 1;
}

void endpoint_close(endpoint_t *endpoint)
{
    if (endpoint->flags & 1)
        _uassert("!endpoint_is_closed( endpoint )", "../drdp/endpoint.cpp", 1218);
    message_t *message;
    while ((message = (message_t *)vlist_peek_head(&endpoint->arrivals)) != 0) {
        drdp_arrival_remove(endpoint->drdp, message);
        vlist_remove(&endpoint->arrivals, message);
        message_destroy_buffer(message, 0);
    }
    endpoint->flags |= 1;
    if (!(endpoint->flags & 2)) {
        if (endpoint_is_in_sync_internal(endpoint))
            endpoint->flags |= 2;
    }
    if ((endpoint->flags >> 1) & 1)
        drdp_endpoint_destroy(endpoint);
}
