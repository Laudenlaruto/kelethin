// Small accessors of srs/route_create.

#include "drdptypes.h"

int vset_add(vset_t *, const void *);
void drdp_resort(route_t *);
int drdp_get_time(const drdp_t *);
int bandwidth_get_bps_limit(bandwidth_t *);
int bandwidth_get_bps_recv(bandwidth_t *);
int bandwidth_get_bps_sent(bandwidth_t *);
void bandwidth_recv(bandwidth_t *, unsigned int, int);
void *vtree_remove(vtree_t *, void *);
route_t *connection_get_route(connection_t *);
void connection_set_route(connection_t *, route_t *);
void vtree_insert(vtree_t *, void *);
void connection_recalc_desired_flush_time(connection_t *);
extern "C" int memcmp(const void *, const void *, __SIZE_TYPE__);
extern "C" void _uassert(const char *, const char *, int);

unsigned int route_get_desired_flush_time(route_t * a0)
{
    return a0->flush_time;
}

int route_is_terminated(route_t * a0)
{
    return a0->terminated;
}

drdp_t *route_get_drdp(route_t * a0)
{
    return a0->drdp;
}

void route_send_reset_endpoint(route_t *a0, unsigned long a1)
{
    vset_add(&a0->reset_endpoints, &a1);
    drdp_resort(a0);
}

void route_set_simulated(route_t *route, int a1, int a2, int a3)
{
    route->simulated = a1;
    route->fF8 = a2;
    route->fFC = a3;
}

int route_get_vnode_offset(int index)
{
    if (!(0 <= index && index < 2))
        _uassert("0 <= index && index < ROUTE_NODE_MAX", "../drdp/route.cpp", 0x84);
    return index * sizeof(vnode_t) + MEMBER_OFFSET(route_t, nodes);
}

int route_get_key_offset(int index)
{
    int offset = -1;
    if (!(0 <= index && index < 2))
        _uassert("0 <= index && index < ROUTE_KEY_MAX", "../drdp/route.cpp", 0x8F);
    switch (index) {
    case 0:
        offset = MEMBER_OFFSET(route_t, flush_time);
        break;
    case 1:
        offset = MEMBER_OFFSET(route_t, id);
        break;
    }
    return offset;
}

int route_get_bps_limit(route_t *route)
{
    return bandwidth_get_bps_limit(&route->bandwidth);
}

int route_get_bps_recv(route_t *route)
{
    return bandwidth_get_bps_recv(&route->bandwidth);
}

int route_get_bps_sent(route_t *route)
{
    return bandwidth_get_bps_sent(&route->bandwidth);
}

void route_record_arrival(route_t *route, int size)
{
    bandwidth_recv(&route->bandwidth, drdp_get_time(route->drdp), size + 0x1C);
}

void route_unlink_connection(connection_t *connection)
{
    route_t *route = connection_get_route(connection);
    if (route) {
        vtree_remove(&route->connections, connection);
        connection_set_route(connection, 0);
    }
}

void route_resort(connection_t *connection)
{
    route_t *route = connection_get_route(connection);
    vtree_t *connections = &route->connections;
    vtree_remove(connections, connection);
    connection_recalc_desired_flush_time(connection);
    vtree_insert(connections, connection);
    drdp_resort(route);
}
