// srs/endpoint: arrivals, and the connections to other endpoints.
#include "drdptypes.h"

struct drdp_t;
struct connection_t;
struct message_t;
struct vtree_t;
struct vlist_t;

extern "C" void _uassert(const char *expression, const char *filename, int lineno);
void *vtree_lookup(const vtree_t *tree, const void *key);
void *vtree_peek_first(vtree_t *tree);
void *vtree_get_next(vtree_t *tree, void *item);
void *vlist_peek_head(vlist_t *list);
void *vlist_get_next(vlist_t *list, void *item);
void vlist_add_tail(vlist_t *list, void *item);
void vlist_remove(vlist_t *list, void *item);
int drdp_is_software_endpoint(unsigned long id);
unsigned long drdp_get_route_endpoint(drdp_t *drdp, unsigned long id);
void drdp_arrival_enqueue(drdp_t *drdp, message_t *message);
void drdp_arrival_remove(drdp_t *drdp, message_t *message);
char *drdp_format_endpoint1(unsigned long id);
char *drdp_format_endpoint2(unsigned long id);
unsigned long endpoint_get_id(const endpoint_t *endpoint);
int endpoint_is_closed(endpoint_t *endpoint);
int endpoint_connection_create(endpoint_t *endpoint, connection_t **connection, unsigned long dst, unsigned long route, unsigned int instance, int open);
void _endpoint_connection_destroy(connection_t *connection, const char *file, int line);
endpoint_t *connection_get_endpoint(connection_t *connection);
int connection_is_closed(connection_t *connection);
int connection_is_in_sync(connection_t *connection);
void connection_destroy(connection_t *connection);
void connection_short_circuit(connection_t *a, connection_t *b);
connection_t *message_get_connection(message_t *message);
void message_set_connection(message_t *message, connection_t *connection);
unsigned long message_get_src(const message_t *message);
unsigned long message_get_dst(const message_t *message);
void message_destroy(message_t *message);

unsigned int endpoint_get_instance(endpoint_t *endpoint)
{
    return endpoint->next_instance++;
}

int endpoint_get_connection(endpoint_t *endpoint, unsigned long id, connection_t **connection)
{
    int result;
    connection_t *found = 0;
    found = (connection_t *)vtree_lookup(&endpoint->connections, &id);
    if (!found) {
        if (!drdp_is_software_endpoint(id) || !drdp_is_software_endpoint(endpoint_get_id(endpoint))) {
            result = -1;
            goto done;
        }
        result = endpoint_connection_create(endpoint, &found, id, drdp_get_route_endpoint(endpoint->drdp, id), endpoint_get_instance(endpoint), 0);
        if (result)
            goto done;
    }
    *connection = found;
    found = 0;
    result = 0;
done:
    if (found)
        connection_destroy(found);
    return result;
}

// The two ends are in this process now: what was sent goes over directly.
void endpoint_reconcile_connections(endpoint_t *endpoint, connection_t *connection, endpoint_t *other)
{
    connection_t *back = 0;
    unsigned long id = other->id;
    drdp_format_endpoint1(endpoint->id);
    drdp_format_endpoint2(id);
    int result = endpoint_get_connection(other, endpoint->id, &back);
    if (!(result == 0))
        _uassert("result == 0", "../drdp/endpoint.cpp", 943);
    connection_short_circuit(connection, back);
    connection_short_circuit(back, connection);
    _endpoint_connection_destroy(connection, "../drdp/endpoint.cpp", 947);
    _endpoint_connection_destroy(back, "../drdp/endpoint.cpp", 948);
}

void endpoint_connection_free_arrivals(connection_t *connection)
{
    endpoint_t *endpoint = connection_get_endpoint(connection);
    message_t *message = (message_t *)vlist_peek_head(&endpoint->arrivals);
    while (message) {
        message_t *next = (message_t *)vlist_get_next(&endpoint->arrivals, message);
        if (message_get_connection(message) == connection) {
            if (drdp_is_software_endpoint(message_get_src(message)) && drdp_is_software_endpoint(message_get_dst(message))) {
                message_set_connection(message, 0);
            } else {
                drdp_arrival_remove(endpoint->drdp, message);
                vlist_remove(&endpoint->arrivals, message);
                message_destroy(message);
            }
        }
        message = next;
    }
}

void endpoint_arrival_enqueue(endpoint_t *endpoint, message_t *message)
{
    connection_t *connection = message_get_connection(message);
    if (endpoint_is_closed(endpoint) || (connection && connection_is_closed(connection)))
        return message_destroy(message);
    vlist_add_tail(&endpoint->arrivals, message);
    drdp_arrival_enqueue(endpoint->drdp, message);
}

static int connections_in_sync(endpoint_t *endpoint)
{
    connection_t *connection = (connection_t *)vtree_peek_first(&endpoint->connections);
    while (connection) {
        if (!connection_is_in_sync(connection))
            return 0;
        connection = (connection_t *)vtree_get_next(&endpoint->connections, connection);
    }
    return 1;
}

int endpoint_is_in_sync(endpoint_t *endpoint)
{
    if (!(endpoint->flags & 2)) {
        if (connections_in_sync(endpoint))
            endpoint->flags |= 2;
    }
    return (endpoint->flags >> 1) & 1;
}
