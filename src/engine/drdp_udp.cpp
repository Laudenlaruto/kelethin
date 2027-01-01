// srs/drdp: a packet that came over UDP.
#include "drdptypes.h"
#include "drdp.h"

struct FILE;
struct route_t;
struct message_t;
struct vtree_t;
struct bandwidth_t;

extern "C" {
void *memcpy(void *to, const void *from, __SIZE_TYPE__ size);
int fprintf(FILE *file, const char *format, ...);
int fflush(FILE *file);
}
void usystem_get_time_string(char *text);
void *vtree_lookup(const vtree_t *tree, const void *key);
void *vtree_peek_first_in_range(vtree_t *tree, void *from, void *to);
void *vtree_get_next_in_range(vtree_t *tree, void *from, void *to, void *item);
void bandwidth_recv(bandwidth_t *bandwidth, unsigned int now, int size);
void buffer_init_read(buffer_t *buffer, const void *data, int size, int swap);
void buffer_read_uns16(buffer_t *buffer, unsigned short *value);
void buffer_read_uns32(buffer_t *buffer, unsigned int *value);
void buffer_read_uns64(buffer_t *buffer, unsigned long *value);
void buffer_read_packed_uns32(buffer_t *buffer, unsigned int *value);
void buffer_read_packed_uns64(buffer_t *buffer, unsigned long *value);
void buffer_readm_uns8(buffer_t *buffer, unsigned char *data, int count);
void buffer_skip(buffer_t *buffer, int count);
int buffer_bytes_remaining(buffer_t *buffer);
char *buffer_get_position_ptr(buffer_t *buffer);
int message_create(message_t **message, endpoint_t *endpoint, connection_t *connection, unsigned long src, unsigned long dst, const void *data, unsigned int size, unsigned char type, unsigned short seqnum, unsigned int time);
unsigned long endpoint_get_id(const endpoint_t *endpoint);
unsigned long connection_get_dst(const connection_t *connection);
const char *connection_get_app_info(const connection_t *connection);
void route_terminate(route_t *route, unsigned char reason);
void route_record_arrival(route_t *route, int size);
connection_t *route_get_first_connection(route_t *route);
connection_t *route_get_next_connection(route_t *route, connection_t *connection);
unsigned int drdp_crc(unsigned int crc, const char *data, unsigned int size);
int drdp_crc_table_lookup(unsigned int crc, int version);
FILE *drdp_get_log(drdp_t *drdp);
unsigned int drdp_get_time(const drdp_t *drdp);
unsigned short drdp_get_port_drdp(const drdp_t *drdp);
void drdp_arrival_enqueue(drdp_t *drdp, message_t *message);
void drdp_address_to_endpoint(const unsigned char *address, unsigned short port, unsigned short drdp_port, unsigned long *id);
void drdp_remap_route_to_address(drdp_t *drdp, const drdp_addr_t *from, drdp_addr_t *to);
void drdp_send_drdp_port_unreachable(drdp_t *drdp, const drdp_addr_t *address, unsigned short port);
void drdp_send_drdp_proto_unreachable(drdp_t *drdp, const drdp_addr_t *address);
int drdp_handle_segment(drdp_t *drdp, buffer_t *buffer, unsigned long route);
int drdp_is_endpoint(unsigned long id);
int drdp_is_hardware_endpoint(unsigned long id);
char *drdp_format_endpoint1(unsigned long id);

// Small functions of the unit that retail expands here (listed from the files they stand in).
static inline int drdp_process_connectionless(drdp_t *drdp, drdp_addr_t *from, buffer_t *buffer)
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

static inline int drdp_consume_crc_get_protocol_version(buffer_t *buffer)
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

static inline void drdp_route_terminate(drdp_t *drdp, drdp_addr_t *address, unsigned char reason)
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

static inline void buffer_read_segment_header(buffer_t *buffer, segment_header_t *header, unsigned long route, unsigned long dst)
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
        header->route = route;
    if (header->flags & 0x1000)
        header->src = header->route;
    else
        buffer_read_packed_uns64(buffer, &header->src);
    if (header->flags & 0x800)
        buffer_read_packed_uns64(buffer, &header->dst);
    else
        header->dst = dst;
}

int drdp_process_udp(drdp_t *drdp, const void *data, int size)
{
    buffer_t buffer;
    unsigned long id;
    drdp_addr_t address;
    unsigned short number;
    unsigned short port;

    bandwidth_recv(&drdp->bandwidth, drdp->now, size + 22);
    buffer_init_read(&buffer, data, size, 1);
    buffer_readm_uns8(&buffer, address.ip, sizeof(address.ip));
    buffer_read_uns16(&buffer, &address.port);
    buffer.data += buffer.pos;
    buffer.size -= buffer.pos;
    buffer.pos = 0;
    buffer_read_uns16(&buffer, &number);
    if (number == 0xFFFF) {
        drdp_addr_t from;
        memcpy(from.ip, address.ip, sizeof(from.ip));
        from.port = address.port;
        return drdp_process_connectionless(drdp, &from, &buffer);
    }

    drdp_remap_route_to_address(drdp, &address, &address);
    drdp_address_to_endpoint(address.ip, address.port, number, &id);
    int version = drdp_consume_crc_get_protocol_version(&buffer);
    if (number == 0xFFFD) {
        if (version != -1 && version != 2)
            drdp_route_terminate(drdp, &address, 14);
        return 0;
    }
    if (version == -1) {
        if (drdp_get_log(drdp)) {
            char time[32];
            usystem_get_time_string(time);
            fprintf(drdp_get_log(drdp), "%s %s packet ignored, crc failure (%u bytes)", time, drdp_format_endpoint1(id), buffer.size);
            route_t *route = (route_t *)vtree_lookup(&drdp->routes, &id);
            if (route) {
                for (connection_t *connection = route_get_first_connection(route); connection; connection = route_get_next_connection(route, connection)) {
                    if (drdp_is_hardware_endpoint(connection_get_dst(connection))) {
                        const char *info = connection_get_app_info(connection);
                        fprintf(drdp_get_log(drdp), "app_info: '%s' ", info ? info : "(0)");
                    }
                }
            }
            fprintf(drdp_get_log(drdp), "\n");
            fflush(drdp_get_log(drdp));
        }
        return -1;
    }
    if (version != 2) {
        if (drdp_get_log(drdp)) {
            char time[32];
            usystem_get_time_string(time);
            fprintf(drdp_get_log(drdp), "%s %s packet ignored, version mismatch: local %u remote %u\n", time, drdp_format_endpoint1(id), 2, version);
            fflush(drdp_get_log(drdp));
        }
        drdp_send_drdp_proto_unreachable(drdp, &address);
        return -1;
    }

    if (!buffer_bytes_remaining(&buffer)) {
        route_t *route = (route_t *)vtree_lookup(&drdp->routes, &id);
        if (route)
            route_terminate(route, 15);
        return 0;
    }
    buffer_read_uns16(&buffer, &port);
    if (port == 0xFFFE)
        port = drdp_get_port_drdp(drdp);
    if (port != drdp_get_port_drdp(drdp)) {
        drdp_send_drdp_port_unreachable(drdp, &address, port);
        return -1;
    }

    // First whether all of it makes sense, then the segments one by one.
    int pos = buffer.pos;
    while (buffer_bytes_remaining(&buffer)) {
        segment_header_t header;
        buffer_read_segment_header(&buffer, &header, id, endpoint_get_id(drdp->self));
        buffer_skip(&buffer, header.size);
        if (buffer.error)
            return -1;
        if (!drdp_is_endpoint(header.dst))
            return -1;
        if (!drdp_is_endpoint(header.src))
            return -1;
    }
    drdp_format_endpoint1(id);
    drdp_get_time(drdp);
    buffer.pos = pos;
    while (buffer_bytes_remaining(&buffer)) {
        int result = drdp_handle_segment(drdp, &buffer, id);
        if (result)
            return result;
    }
    route_t *route = (route_t *)vtree_lookup(&drdp->routes, &id);
    if (route)
        route_record_arrival(route, size - 6);
    return 0;
}
