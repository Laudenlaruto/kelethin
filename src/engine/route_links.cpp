// srs/route: the connections of a route.
#include "drdptypes.h"

typedef int (*compare_t)(const void *a, const void *b);
struct reset_connection_t;
struct reset_endpoint_t;

extern "C" {
void *malloc(__SIZE_TYPE__ size);
void *memset(void *p, int c, __SIZE_TYPE__ size);
}
int uns32_cmp(const unsigned int *a, const unsigned int *b);
int reset_connection_cmp(const reset_connection_t *a, const reset_connection_t *b);
int reset_endpoint_cmp(const reset_endpoint_t *a, const reset_endpoint_t *b);
int message_get_vlink_offset(int index);
int connection_get_vnode_offset(int index);
int connection_get_key_offset(int index);
void route_destroy(route_t *route);
void vlist_init(vlist_t *list, int link, compare_t compare, int key);
void vtree_init(vtree_t *tree, int link, compare_t compare, int key);
void vset_init(vset_t *set, compare_t compare, int size);
void bandwidth_init(bandwidth_t *bandwidth, int limit, int size);
int vtree_get_size(vtree_t *tree);
void vtree_insert(vtree_t *tree, void *item);
void *vtree_remove(vtree_t *tree, void *item);
void *vtree_peek_first(vtree_t *tree);
void *vtree_get_next(vtree_t *tree, void *item);
int vset_get_size(vset_t *set);
int vlist_get_size(vlist_t *list);
route_t *connection_get_route(connection_t *connection);
void connection_set_route(connection_t *connection, route_t *route);
int drdp_get_time(const drdp_t *drdp);
float drdp_get_flush_interval(drdp_t *drdp);
void bandwidth_set_bps_limit(bandwidth_t *bandwidth, unsigned int time, int limit);
void bandwidth_set_queue_size_max(bandwidth_t *bandwidth, int size);

int route_create(route_t **out, drdp_t *drdp, unsigned long id)
{
    int result;
    route_t *route = (route_t *)malloc(sizeof(route_t));
    vlist_t *messages = &route->messages;
    vtree_t *connections = &route->connections;
    if (!route) {
        result = -2;
    } else {
        route->magic = *(const magic_t *)"ROUTE";
        route->drdp = drdp;
        route->flush_time = drdp_get_time(drdp);
        route->id = id;
        vlist_init(messages, message_get_vlink_offset(0), 0, 0);
        vtree_init(connections, connection_get_vnode_offset(2), (compare_t)uns32_cmp, connection_get_key_offset(1));
        bandwidth_init(&route->bandwidth, 3000, 300);
        vset_init(&route->reset_connections, (compare_t)reset_connection_cmp, 32);
        vset_init(&route->reset_endpoints, (compare_t)reset_endpoint_cmp, 8);
        route->fF8 = 0;
        route->simulated = 0;
        route->fFC = 0;
        route->terminated = 0;
        route->flush_number = 0;
        memset(route->f108, 0, sizeof(route->f108));
        *out = route;
        route = 0;
        result = 0;
    }
    if (route)
        route_destroy(route);
    return result;
}

// Whether nothing needs the route any more.
int route_destroy_check(route_t *route)
{
    int result = 0;
    if (vtree_get_size(&route->connections) == 0 && vset_get_size(&route->reset_connections) == 0 && vset_get_size(&route->reset_endpoints) == 0
        && vlist_get_size(&route->messages) == 0)
        result = 1;
    return result;
}

void route_link_connection(route_t *route, connection_t *connection)
{
    route_t *old = connection_get_route(connection);
    if (old) {
        vtree_remove(&old->connections, connection);
        connection_set_route(connection, 0);
    }
    vtree_insert(&route->connections, connection);
    connection_set_route(connection, route);
}

void route_set_bps_limit(route_t *route, int limit)
{
    bandwidth_t *bandwidth = &route->bandwidth;
    bandwidth_set_bps_limit(bandwidth, drdp_get_time(route->drdp), limit);
    bandwidth_set_queue_size_max(bandwidth, (int)(limit * drdp_get_flush_interval(route->drdp)));
}

connection_t *route_get_first_connection(route_t *route)
{
    void *item = vtree_peek_first(&route->connections);
    connection_t *connection = (connection_t *)item;
    return connection;
}

connection_t *route_get_next_connection(route_t *route, connection_t *connection)
{
    void *item = vtree_get_next(&route->connections, connection);
    connection_t *next = (connection_t *)item;
    return next;
}
