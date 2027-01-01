// Small accessors of srs/endpoint_create.
#include "drdptypes.h"

int drdp_get_time(const drdp_t *);
void drdp_arrival_remove(drdp_t *, message_t *);
void vlist_remove(vlist_t *, void *);
void vtree_insert(vtree_t *, void *);
void *vtree_remove(vtree_t *, void *);
void drdp_connection_insert(drdp_t *, connection_t *);
void drdp_connection_remove(connection_t *);
endpoint_t *connection_get_endpoint(connection_t *);
void endpoint_destroy_buffer(endpoint_t *, buffer_t *);
int drdp_endpoint_create(drdp_t *, endpoint_t **);
int drdp_has_endpoint(const drdp_t *, const endpoint_t *);
int drdp_is_software_endpoint(unsigned long);
unsigned long connection_get_dst(const connection_t *);
void *vtree_lookup(const vtree_t *, const void *);
extern "C" int memcmp(const void *, const void *, __SIZE_TYPE__);

unsigned long endpoint_get_id(endpoint_t const * a0)
{
    return a0->id;
}

drdp_t *endpoint_get_drdp(endpoint_t * a0)
{
    return a0->drdp;
}

void *endpoint_get_app_ptr(endpoint_t const * a0)
{
    return a0->app;
}

int endpoint_is_closed(endpoint_t * a0)
{
    return a0->flags & 0x1;
}

int endpoint_get_vnode_offset(int a0)
{
    return a0 == 0 ? MEMBER_OFFSET(endpoint_t, node) : -1;
}

int endpoint_get_key_offset(int a0)
{
    return a0 == 0 ? MEMBER_OFFSET(endpoint_t, id) : -1;
}

void endpoint_arrival_remove(endpoint_t *a0, message_t *a1)
{
    drdp_arrival_remove(a0->drdp, a1);
    vlist_remove(&a0->arrivals, a1);
}

void endpoint_connection_insert(endpoint_t *a0, connection_t *a1)
{
    vtree_insert(&a0->connections, a1);
    drdp_connection_insert(a0->drdp, a1);
}

void endpoint_connection_remove(connection_t *a0)
{
    vtree_remove(&connection_get_endpoint(a0)->connections, a0);
    drdp_connection_remove(a0);
}

int endpoint_get_instance(endpoint_t *a0)
{
    return a0->next_instance++;
}

int endpoint_get_time(endpoint_t *a0)
{
    return drdp_get_time(a0->drdp);
}

void endpoint_destroy(endpoint_t *a0)
{
    endpoint_destroy_buffer(a0, 0);
}

void endpoint_set_app_ptr(endpoint_t *a0, void *a1)
{
    a0->app = a1;
}

int endpoint_open(endpoint_t **a0, drdp_t *a1)
{
    return drdp_endpoint_create(a1, a0);
}

static inline bool endpointCheck(const endpoint_t *endpoint)
{
    bool valid = memcmp(endpoint, "ENDPOINT", 4) == 0;
    if (valid)
        valid = drdp_has_endpoint(endpoint->drdp, endpoint);
    return valid;
}

bool endpoint_is_valid(const endpoint_t *endpoint)
{
    return endpointCheck(endpoint);
}

bool endpoint_has_connection(const endpoint_t *endpoint, const connection_t *connection)
{
    unsigned long dst = connection_get_dst(connection);
    return endpointCheck(endpoint)
        && vtree_lookup(&endpoint->connections, &dst) == connection;
}

void *endpoint_find_connection(endpoint_t *endpoint, unsigned long id)
{
    void *connection = vtree_lookup(&endpoint->connections, &id);
    if (connection && drdp_is_software_endpoint(endpoint->id) && drdp_is_software_endpoint(id))
        connection = 0;
    return connection;
}
