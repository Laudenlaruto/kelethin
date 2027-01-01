// srs/drdp: opening it on an address.
#include "drdptypes.h"

typedef int (*compare_t)(const void *a, const void *b);

enum { DRDP_ROLE_MASTER, DRDP_ROLE_LEADER };

extern "C" {
void *__wrap_malloc(unsigned int size);
void *memset(void *to, int value, __SIZE_TYPE__ size);
}
void bandwidth_init(bandwidth_t *bandwidth, int a, int b);
void route_table_init(route_table_t *table, unsigned long first, unsigned long last);
void route_cache_init(route_cache_t *cache);
void vtree_init(vtree_t *tree, int node, compare_t compare, int key);
void vtree_insert(vtree_t *tree, void *item);
void vlist_init(vlist_t *list, int link, compare_t compare, int key);
int endpoint_get_vnode_offset(int which);
int endpoint_get_key_offset(int which);
int route_get_vnode_offset(int which);
int route_get_key_offset(int which);
int leader_get_vnode_offset(int which);
int leader_get_key_offset(int which);
int connection_get_vnode_offset(int which);
int connection_get_key_offset(int which);
int message_get_vlink_offset(int which);
int uns64_cmp(const unsigned long *a, const unsigned long *b);
int uns32_cmp(const unsigned int *a, const unsigned int *b);
int usocket_create(usocket_t **socket, int type, ipaddress_t *local, const ipaddress_t *remote);
int endpoint_create(endpoint_t **endpoint, drdp_t *drdp, unsigned long id);
void default_callback_leader_add(drdp_t *drdp, connection_t *connection);
void default_callback_leader_remove(drdp_t *drdp, connection_t *connection);
void drdp_assign_endpoint_block_master(drdp_t *drdp);
void drdp_destroy(drdp_t *drdp);

inline void endpoints_init(vtree_t *endpoints)
{
    vtree_init(endpoints, endpoint_get_vnode_offset(0), (compare_t)uns64_cmp, endpoint_get_key_offset(0));
}

inline void routes_by_desired_flush_time_init(vtree_t *routes)
{
    vtree_init(routes, route_get_vnode_offset(0), (compare_t)uns32_cmp, route_get_key_offset(0));
}

inline void routes_init(vtree_t *routes)
{
    vtree_init(routes, route_get_vnode_offset(1), (compare_t)uns64_cmp, route_get_key_offset(1));
}

inline void leaders_init(vtree_t *leaders)
{
    vtree_init(leaders, leader_get_vnode_offset(0), (compare_t)uns64_cmp, leader_get_key_offset(0));
}

inline void arrivals_init(vlist_t *arrivals)
{
    vlist_init(arrivals, message_get_vlink_offset(1), 0, 0);
}

inline void connections_init(vtree_t *connections)
{
    vtree_init(connections, connection_get_vnode_offset(1), (compare_t)uns64_cmp, connection_get_key_offset(0));
}

// drdp_addr_to_ipaddress(), expanded.
inline void addr_to_ipaddress(const drdp_addr_t *address, ipaddress_t *ip)
{
    *(ipaddr4_t *)ip->ip = *(const ipaddr4_t *)address->ip;
    ip->port = address->port;
}

// The endpoint of the program itself; three numbers have a meaning of their own.
inline unsigned long drdp_self_endpoint(unsigned int instance)
{
    unsigned long id = instance & 0xFFFF;
    if (id == 0xFFFF)
        id = 0;
    if (id == 0xFFFE)
        id = 1;
    unsigned long result = id != 0xFFFD ? id : 2;
    return result | 0xFFFFFFFFFFFF0000UL;
}

int drdp_create_addr(drdp_t **out, const drdp_addr_t *address, int role, unsigned int now, bool simulated, void *user, leader_callback_t added, leader_callback_t removed, endpoint_callback_t endpointRemoved, int a, int b)
{
    int result;
    drdp_t *drdp = (drdp_t *)__wrap_malloc(sizeof(drdp_t));
    if (!drdp) {
        result = -2;
    } else {
        memset(drdp, 0, sizeof(drdp_t));
        drdp->magic = *(const magic_t *)"DRDP";
        drdp->simulated = simulated;
        drdp->socketCount = 0;
        drdp->socket = 0;
        drdp->now = now;
        drdp->f1C0 = now;
        drdp->f1C4 = now;
        drdp->bytes_sent = 0;
        drdp->received = 0;
        drdp->f1B8 = 0;
        drdp->f1BC = now;
        drdp->role = role;
        drdp->leader = 0;
        drdp->info = 0;
        drdp->info_size = 0;
        drdp->self = 0;
        drdp->log = 0;
        memset(drdp->endpoint_block, 0, sizeof(drdp->endpoint_block));
        bandwidth_init(&drdp->bandwidth, a, b);
        route_table_init(&drdp->routeTable, 2048, 0xFFFFFFFFUL);
        route_cache_init(&drdp->routeCache);
        drdp->user = user;
        if (!added)
            drdp->leaderSetCallback = default_callback_leader_add;
        else
            drdp->leaderSetCallback = added;
        if (!removed)
            drdp->leaderRemoveCallback = default_callback_leader_remove;
        else
            drdp->leaderRemoveCallback = removed;
        drdp->endpointRemoveCallback = endpointRemoved;
        drdp->f1CE = 1;
        endpoints_init(&drdp->endpoints);
        routes_by_desired_flush_time_init(&drdp->routeTimes);
        routes_init(&drdp->routes);
        leaders_init(&drdp->leaders);
        arrivals_init(&drdp->arrivals);
        connections_init(&drdp->connections);
        drdp->sockets[1] = 0;
        drdp->sockets[0] = 0;
        addr_to_ipaddress(address, &drdp->address);
        result = usocket_create(&drdp->sockets[drdp->socketCount], 0, &drdp->address, 0);
        if (result == 0) {
            drdp->socketCount++;
            ipaddress_t local;
            *(ipaddr4_t *)local.ip = *(const ipaddr4_t *)address->ip;
            local.port = 0;
            if (usocket_create(&drdp->sockets[drdp->socketCount], 1, &local, 0) == 0)
                drdp->socketCount++;
            result = endpoint_create(&drdp->self, drdp, drdp_self_endpoint(now));
            if (result == 0) {
                vtree_insert(&drdp->endpoints, drdp->self);
                if (role == DRDP_ROLE_MASTER) {
                    drdp->endpoint_block[0].next = 0;
                    drdp->endpoint_block[0].remaining = 0;
                    drdp->endpoint_block[1].next = 2048;
                    drdp->endpoint_block[1].remaining = 0xFFFFF800;
                    drdp_assign_endpoint_block_master(drdp);
                }
                *out = drdp;
                drdp = 0;
            }
        }
    }
    if (drdp)
        drdp_destroy(drdp);
    return result;
}
