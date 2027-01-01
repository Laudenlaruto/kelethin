// srs/endpoint: a segment for an endpoint finds its connection, or makes one.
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

int close_set_lookup(close_set_t *set, unsigned long id, unsigned int instance);
void close_set_release_expired(close_set_t *set, unsigned int now);
int drdp_is_remote_hardware_endpoint(unsigned long id);
int drdp_is_client(drdp_t *drdp);
void drdp_endpoint_to_address(unsigned long id, unsigned char *ip, unsigned short *port, unsigned short *number);
void drdp_address_to_endpoint(const unsigned char *ip, unsigned short port, unsigned short number, unsigned long *id);
unsigned long drdp_get_route_endpoint(drdp_t *drdp, unsigned long id);
int connection_get_bps_limit(connection_t *connection);
void connection_set_bps_limit(connection_t *connection, int limit);
void connection_set_remote_id(connection_t *connection, unsigned long id);
int connection_handle_reset(connection_t *connection, const segment_header_t *header);
int connection_handle_segment(connection_t *connection, const segment_header_t *header, buffer_t *buffer);
void connection_terminate_reason(connection_t *connection, int now, unsigned char reason);
void connection_rx_reset(connection_t *connection);
int connection_is_terminated(connection_t *connection);
void connection_send_reset(connection_t *connection, void *data, int size);
void _endpoint_connection_destroy(connection_t *connection, const char *filename, int lineno);
int endpoint_connection_create(endpoint_t *endpoint, connection_t **connection, unsigned long dst, unsigned long route_id, unsigned int instance, int open);
void endpoint_send_reset_connection(endpoint_t *endpoint, const segment_header_t *segment_header);
char *buffer_get_position_ptr(buffer_t *buffer);
void buffer_init_read(buffer_t *buffer, const void *data, int size, int flags);
void buffer_skip(buffer_t *buffer, int count);

static inline unsigned int endpoint_get_instance(endpoint_t *endpoint)
{
    return endpoint->next_instance++;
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

int endpoint_handle_segment(endpoint_t *endpoint, segment_header_t *segment_header, buffer_t *buffer)
{
    connection_t *connection = 0;
    int created = 0;
    int result;

    if (segment_header->flags & 0x2000) {
        if (close_set_lookup(&endpoint->closed, segment_header->src, segment_header->dst_instance)) {
            if (segment_header->flags & 0x2000) {
                drdp_format_endpoint1(segment_header->src);
                drdp_format_endpoint2(segment_header->dst);
            }
            endpoint_send_reset_connection(endpoint, segment_header);
            goto skip;
        }
    }
    close_set_release_expired(&endpoint->closed, drdp_get_time(endpoint->drdp));
    if (!((segment_header->flags & 0x20000) == 0))
        _uassert("( segment_header->flags & SEGMENT_HEADER_RESET_ENDPOINT ) == 0", "../drdp/endpoint.cpp", 484);

    connection = (connection_t *)vtree_lookup(&endpoint->connections, &segment_header->src);
    if (!connection && drdp_is_remote_hardware_endpoint(segment_header->src)) {
        // It may be known by its address alone so far.
        unsigned long id;
        unsigned short number;
        drdp_addr_t address;
        drdp_endpoint_to_address(segment_header->src, address.ip, &address.port, &number);
        drdp_address_to_endpoint(address.ip, address.port, 0xFFFE, &id);
        connection = (connection_t *)vtree_lookup(&endpoint->connections, &id);
        if (connection) {
            route_t *route;
            result = drdp_get_route(endpoint->drdp, drdp_get_route_endpoint(endpoint->drdp, segment_header->src), &route);
            if (result)
                goto done;
            drdp_format_endpoint1(segment_header->src);
            int limit = connection_get_bps_limit(connection);
            endpoint_connection_remove(connection);
            route_unlink_connection(connection);
            connection_set_remote_id(connection, segment_header->src);
            route_link_connection(route, connection);
            endpoint_connection_insert(endpoint, connection);
            connection_set_bps_limit(connection, limit);
        }
    }

    if (connection) {
        if (segment_header->flags & 0x10000) {
            result = connection_handle_reset(connection, segment_header);
            goto done;
        }
        if ((segment_header->flags & 0x2000) && connection_has_instance_remote(connection) && segment_header->dst_instance != connection_get_instance_remote(connection)) {
            if (segment_header->dst_instance != connection_get_instance_remote(connection)) {
                if (drdp_is_hardware_endpoint(segment_header->src) || drdp_is_hardware_endpoint(segment_header->dst)) {
                    if (segment_header->flags & 0x4000)
                        connection_terminate_reason(connection, 1, 11);
                } else {
                    connection_rx_reset(connection);
                }
            }
        }
    }
    if (!connection) {
        if ((segment_header->flags & 0x2000) && !(segment_header->flags & 0x10000)) {
            unsigned long route = drdp_is_client(endpoint->drdp) ? segment_header->route : drdp_get_route_endpoint(endpoint->drdp, segment_header->src);
            unsigned int instance;
            int open;
            if (segment_header->flags & 0x4000) {
                instance = segment_header->dst_instance;
                open = 2;
            } else {
                instance = endpoint_get_instance(endpoint);
                open = 0;
            }
            created = 1;
            result = endpoint_connection_create(endpoint, &connection, segment_header->src, route, instance, open);
            if (result)
                goto done;
        } else {
            endpoint_send_reset_connection(endpoint, segment_header);
        }
    }
    if (connection) {
        if (connection_is_terminated(connection)) {
            unsigned char reason = 4;
            connection_send_reset(connection, &reason, 1);
        } else {
            buffer_t body;
            buffer_init_read(&body, buffer_get_position_ptr(buffer), segment_header->size, 1);
            result = connection_handle_segment(connection, segment_header, &body);
            if (result) {
                if (created)
                    _endpoint_connection_destroy(connection, "../drdp/endpoint.cpp", 653);
                goto done;
            }
        }
    }
skip:
    buffer_skip(buffer, segment_header->size);
    result = 0;
done:
    return result;
}
