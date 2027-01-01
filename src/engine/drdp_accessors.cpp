// Small members of srs/drdp.

#include "drdptypes.h"
#include "drdp.h"

class endpoint_t;
class connection_t;
class message_t;
class route_t;
struct vtree_t;
struct vlist_t;
struct vnode_t;
struct route_table_t;
struct route_cache_t;
struct drdp_addr_t;
struct bandwidth_t;

unsigned long endpoint_get_id(const endpoint_t *);
endpoint_t *connection_get_endpoint(connection_t *);
drdp_t *endpoint_get_drdp(endpoint_t *);
int route_table_find(route_table_t *, unsigned long, unsigned long *);
void *vtree_lookup(const vtree_t *, const void *);
void vtree_insert(vtree_t *, void *);
void *vtree_remove(vtree_t *, void *);
void vlist_add_tail(vlist_t *, void *);
void vlist_remove(vlist_t *, void *);
int unet_gethostname(char *, int);
int unet_get_local_address(ipaddress_t *);
void drdp_format_endpoint(char *, unsigned long);
int bandwidth_get_bps_sent(bandwidth_t *);
int bandwidth_get_bps_recv(bandwidth_t *);
#ifdef FAYDARK_PC              // a float, which the original hands on unseen
float bandwidth_get_process_interval_max(bandwidth_t *);
#else
int bandwidth_get_process_interval_max(bandwidth_t *);
#endif
void route_cache_address_to_route(route_cache_t *, const drdp_addr_t *, drdp_addr_t *, unsigned int);
void route_cache_route_to_address(route_cache_t *, const drdp_addr_t *, drdp_addr_t *, unsigned int);
drdp_t *route_get_drdp(route_t *);
void route_destroy(route_t *);

void drdp_addr_to_ipaddress(const drdp_addr_t *a0, ipaddress_t *a1)
{
    *(ipaddr4_t *)a1->ip = *(const ipaddr4_t *)a0;
    a1->port = ((const ipaddress_t *)a0)->port;
}

void ipaddress_to_drdp_addr(const ipaddress_t *a0, drdp_addr_t *a1)
{
    *(ipaddr4_t *)a1 = *(const ipaddr4_t *)a0->ip;
    ((ipaddress_t *)a1)->port = a0->port;
}

int drdp_gethostname(char *a0, int a1)
{
    return unet_gethostname(a0, a1);
}

void drdp_set_time(drdp_t *a0, unsigned int a1)
{
    if ((int)(a1 - a0->f1BC) > 1000) {
        a0->bytes_sent = 0;
        a0->received = 0;
        a0->f1B8 = 0;
        a0->f1BC = a1;
    }
    a0->now = a1;
}

unsigned int drdp_get_time(const drdp_t *a0)
{
    return a0->now;
}

int drdp_get_sw_endpoint_status(drdp_t *a0, unsigned long a1)
{
    unsigned long v;
    if (route_table_find(&a0->routeTable, a1, &v) == -1) {
        return 1;
    }
    return v != ~0UL ? 2 : 0;
}

int drdp_endpoint_is_local(const drdp_t *a0, unsigned long a1)
{
    return vtree_lookup(&a0->endpoints, &a1) != 0;
}

void *drdp_find_endpoint(drdp_t *a0, unsigned long a1)
{
    return vtree_lookup(&a0->endpoints, &a1);
}

void drdp_arrival_enqueue(drdp_t *a0, message_t *a1)
{
    vlist_add_tail(&a0->arrivals, a1);
}

void drdp_arrival_remove(drdp_t *a0, message_t *a1)
{
    vlist_remove(&a0->arrivals, a1);
}

int drdp_is_hardware_endpoint(unsigned long a0)
{
    return a0 != ~0UL && (a0 >> 56) && (a0 & 0xFFFF0000UL);
}

int drdp_is_local_hardware_endpoint(unsigned long a0)
{
    int r = 0;
    if (a0 != ~0UL)
        r = (a0 & 0xFFFFFFFFFFFF0000UL) == 0xFFFFFFFFFFFF0000UL;
    return r;
}

int drdp_is_remote_hardware_endpoint(unsigned long a0)
{
    int r = 0;
    if (a0 != ~0UL && (a0 >> 56)) {
        r = 1;
        if ((a0 & 0xFFFFFFFFFFFF0000UL) == 0xFFFFFFFFFFFF0000UL)
            r = 0;
    }
    return r;
}

unsigned short drdp_get_port_udp(const drdp_t *a0)
{
    return a0->address.port;
}

int drdp_get_port_drdp(const drdp_t *a0)
{
    return (unsigned short)endpoint_get_id(a0->self);
}

void drdp_set_port_udp(drdp_t *a0, unsigned short a1)
{
    a0->address.port = a1;
}

connection_t *drdp_get_master_connection(drdp_t *a0)
{
    return a0->leader;
}

void drdp_connection_insert(drdp_t *a0, connection_t *a1)
{
    vtree_insert(&a0->connections, a1);
}

void drdp_connection_remove(connection_t *a0)
{
    vtree_remove(&endpoint_get_drdp(connection_get_endpoint(a0))->connections, a0);
}

int drdp_get_bps_sent(drdp_t *a0)
{
    return bandwidth_get_bps_sent(&a0->bandwidth);
}

int drdp_get_bps_recv(drdp_t *a0)
{
    return bandwidth_get_bps_recv(&a0->bandwidth);
}

int drdp_is_leader_endpoint(drdp_t *a0, unsigned long a1)
{
    int *v = (int *)vtree_lookup(&a0->leaders, &a1);
    return v && v[6];
}

endpoint_t *drdp_get_system_endpoint(drdp_t *a0)
{
    return a0->self;
}

int drdp_is_client(drdp_t *a0)
{
    return a0->role == 2;
}

int drdp_get_local_address(unsigned char *a0)
{
    ipaddress_t address;
    int result = unet_get_local_address(&address);
    if (!result) {
        *(ipaddr4_t *)a0 = *(ipaddr4_t *)address.ip;
    }
    return result;
}

void drdp_set_app_ptr(drdp_t *a0, void *a1)
{
    a0->user = a1;
}

void *drdp_get_app_ptr(const drdp_t *a0)
{
    return a0->user;
}

const int *drdp_get_bind_address(const drdp_t *a0)
{
    return (const int *)a0->address.ip;
}

void drdp_remap_address_to_route(drdp_t *a0, const drdp_addr_t *a1, drdp_addr_t *a2)
{
    route_cache_address_to_route(&a0->routeCache, a1, a2, a0->now);
}

void drdp_remap_route_to_address(drdp_t *a0, const drdp_addr_t *a1, drdp_addr_t *a2)
{
    route_cache_route_to_address(&a0->routeCache, a1, a2, a0->now);
}

void *drdp_get_log(drdp_t *a0)
{
    return a0->log;
}

#ifdef FAYDARK_PC
float drdp_get_flush_interval(drdp_t *a0)
#else
int drdp_get_flush_interval(drdp_t *a0)
#endif
{
    return bandwidth_get_process_interval_max(&a0->bandwidth);
}

void drdp_route_destroy(route_t *a0)
{
    drdp_t *drdp = route_get_drdp(a0);
    vtree_remove(&drdp->routes, a0);
    vtree_remove(&drdp->routeTimes, a0);
    route_destroy(a0);
}
