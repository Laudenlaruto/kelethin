// Small accessors of srs/connection_init.
#include "connection.h"

void connection_destroy_buffer(connection_t *, buffer_t *);
void connection_close_internal(connection_t *, int);
void connection_send(connection_t *, const void *, int, int);
void route_set_simulated(route_t *, int, int, int);
void route_set_bps_limit(route_t *, int);
int route_get_bps_limit(route_t *);
int route_get_bps_sent(route_t *);
int route_get_bps_recv(route_t *);

int drdp_is_leader_endpoint(drdp_t *, unsigned long);
void drdp_format_endpoint(char *, unsigned long);
void *drdp_get_log(drdp_t *);

extern "C" void free(void *);
extern "C" char *__wrap_strdup(const char *);
void drdp_validate_send(int, int);
void connection_send_internal(connection_t *, const unsigned char *, int, int);

route_t *connection_get_route(connection_t * a0)
{
    return a0->route;
}

int connection_get_desired_flush_time(connection_t * a0)
{
    return a0->desired_flush_time;
}

unsigned long connection_get_src(connection_t const * a0)
{
    return a0->src;
}

unsigned long connection_get_dst(connection_t const * a0)
{
    return a0->dst;
}

void *connection_get_app_ptr(connection_t const * a0)
{
    return a0->app_ptr;
}

char *connection_get_app_info(connection_t const * a0)
{
    return a0->app_info;
}

int connection_get_instance_remote(connection_t * a0)
{
    return a0->dst_instance;
}

int connection_get_instance_local(connection_t * a0)
{
    return a0->src_instance;
}

int connection_get_last_route_flush_number(connection_t * a0)
{
    return a0->last_route_flush_number;
}

endpoint_t *connection_get_endpoint(connection_t * a0)
{
    return a0->endpoint;
}

int connection_get_time_last_instance_arrival(connection_t const * a0)
{
    return a0->instance_arrival_time;
}

int connection_get_vnode_offset(int a0)
{
    return a0 * sizeof(vnode_t) + MEMBER_OFFSET(connection_t, nodes);
}

void connection_destroy(connection_t *a0)
{
    connection_destroy_buffer(a0, 0);
}

int connection_is_closed(connection_t *a0)
{
    return (a0->flags & 0x800) != 0;
}

void connection_set_route(connection_t *a0, route_t *a1)
{
    a0->route = a1;
}

void connection_set_app_ptr(connection_t *a0, void *a1)
{
    a0->app_ptr = a1;
}

int connection_has_instance_ack(connection_t *a0)
{
    return a0->flags & 0x40;
}

int connection_has_instance_remote(connection_t *a0)
{
    return a0->flags & 0x20;
}

void connection_terminate_reason(connection_t *a0, int a1, unsigned char a2)
{
    connection_terminate(a0, a1, &a2, 1);
}

int connection_is_terminated(connection_t *a0)
{
    return (a0->flags & 0x100) != 0;
}

void connection_close(connection_t *a0)
{
    connection_close_internal(a0, 0);
}

void connection_close_now(connection_t *a0)
{
    connection_close_internal(a0, 1);
}

void connection_set_simulated(connection_t *a0, int a1, int a2, int a3)
{
    route_set_simulated(a0->route, a1, a2, a3);
}

void connection_set_bps_limit(connection_t *a0, int a1)
{
    route_set_bps_limit(a0->route, a1);
}

int connection_get_bps_limit(connection_t *a0)
{
    return route_get_bps_limit(a0->route);
}

int connection_get_bps_sent(connection_t *a0)
{
    return route_get_bps_sent(a0->route);
}

int connection_get_bps_recv(connection_t *a0)
{
    return route_get_bps_recv(a0->route);
}

int connection_send_instance_push(const connection_t *a0)
{
    return a0->flags & 0x80;
}

void connection_get_arrival_history(connection_t *a0, unsigned long *a1)
{
    *a1 = a0->f1158;
}

void connection_get_arrival_number(connection_t *a0, unsigned short *a1)
{
    *a1 = a0->f1148;
}

void connection_get_timeout(connection_t *a0, int *a1)
{
    *a1 = a0->rtt_max;
}

void connection_get_ping_time(connection_t *a0, int *a1)
{
    *a1 = a0->rtt_samples[0];
    for (int i = 0; i < 15; i++) {
        int v = a0->rtt_samples[1 + i];
        *a1 = *a1 < v ? *a1 : v;
    }
}

void connection_set_debug(connection_t *a0, int a1)
{
    if (a1) {
        a0->flags |= 0x400;
    } else {
        a0->flags &= ~0x400;
    }
}

int connection_get_debug(connection_t *a0)
{
    return (a0->flags >> 10) & 1;
}

int connection_get_leader(connection_t *a0)
{
    return drdp_is_leader_endpoint(endpoint_get_drdp(a0->endpoint), a0->dst);
}

void connection_set_failure(connection_t *a0, int a1, int a2, int a3)
{
    a0->f1170 = a1;
    a0->f1174 = a2;
    a0->f1178 = a3;
}

void connection_set_remote_id(connection_t *a0, unsigned long a1)
{
    a0->dst = a1;
    drdp_format_endpoint(a0->name, a1);
}

void *connection_get_log(connection_t *a0)
{
    return drdp_get_log(endpoint_get_drdp(a0->endpoint));
}

int connection_get_debug_time(connection_t *a0)
{
    return (int)(a0->fA4 - a0->desired_flush_time) > 0 ? a0->fA4 : a0->desired_flush_time;
}

void connection_send_uns8(connection_t *a0, unsigned char a1)
{
    connection_send(a0, &a1, 1, 0xF9);
}

void connection_set_app_info(connection_t *a0, char *a1)
{
    if (a0->app_info) {
        free(a0->app_info);
        a0->app_info = 0;
    }
    if (a1)
        a0->app_info = __wrap_strdup(a1);
}

int connection_is_sw_sw(connection_t *a0)
{
    return drdp_is_software_endpoint(a0->src) && drdp_is_software_endpoint(a0->dst);
}

int connection_get_key_offset(int index)
{
    int offset = -1;
    if (!(0 <= index && index < 2))
        _uassert("0 <= index && index < CONNECTION_KEY_COUNT", "../drdp/connection.cpp", 0x14A);
    switch (index) {
    case 0:
        offset = MEMBER_OFFSET(connection_t, dst);
        break;
    case 1:
        offset = MEMBER_OFFSET(connection_t, desired_flush_time);
        break;
    }
    return offset;
}

bool connection_is_valid(const connection_t *connection)
{
    bool valid = memcmp(connection, "CONNECTION", 4) == 0;
    if (valid)
        valid = endpoint_has_connection(connection->endpoint, connection);
    return valid;
}

void connection_send(connection_t *connection, const void *data, int size, int flags)
{
    drdp_validate_send(size, flags);
    connection_send_internal(connection, (const unsigned char *)data, size, flags);
}

// Closed for good now, or as soon as everything is acknowledged.
void connection_close_internal(connection_t *connection, int now)
{
    if (!(connection_is_valid(connection)))
        _uassert("connection_is_valid( connection )", "../drdp/connection.cpp", 3818);
    if (!(drdp_is_local_hardware_endpoint(connection->src) || drdp_is_remote_hardware_endpoint(connection->dst)))
        _uassert("drdp_is_local_hardware_endpoint( connection->local_id ) || drdp_is_remote_hardware_endpoint( connection->remote_id )", "../drdp/connection.cpp", 3822);
    if (connection_is_closed(connection))
        _uassert("!connection_is_closed( connection )", "../drdp/connection.cpp", 3823);
    endpoint_connection_free_arrivals(connection);
    connection->flags |= 0x800;
    if (now || connection_is_in_sync(connection)) {
        unsigned char reason = 10;
        connection_terminate(connection, 1, &reason, 1);
        _endpoint_connection_destroy(connection, "../drdp/connection.cpp", 3838);
    }
}
