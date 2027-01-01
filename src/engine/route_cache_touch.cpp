// srs/route_cache: which address really stands behind another one, and until when. The first functions of the unit: the rest is in route_cache.cpp.
#include "drdptypes.h"

typedef int (*vcompare_t)(const void *, const void *);

extern "C" {
void *malloc(__SIZE_TYPE__ size);
void free(void *p);
}
int rce_get_vlink_offset(int index);
int rce_get_key_offset(int index);
int drdp_addr_t_cmp(const drdp_addr_t *a, const drdp_addr_t *b);
int uns32_cmp(const unsigned int *a, const unsigned int *b);
char *drdp_format_addr1(const drdp_addr_t *address);
char *drdp_format_addr2(const drdp_addr_t *address);
void vtree_init(vtree_t *tree, int link, vcompare_t compare, int key);
void vtree_insert(vtree_t *tree, void *item);
void *vtree_remove(vtree_t *tree, void *item);
void *vtree_lookup(const vtree_t *tree, const void *key);
void vlist_init(vlist_t *list, int link, vcompare_t compare, int key);
void vlist_insert(vlist_t *list, void *item);
void vlist_remove(vlist_t *list, void *item);
void route_cache_release_expired(route_cache_t *cache, unsigned int now);
void *vlist_remove_head(vlist_t *list);
void *vlist_peek_head(vlist_t *list);

static void rce_destroy(route_cache_t *cache, rce_t *entry)
{
    vtree_remove(&cache->by_address, entry);
    vtree_remove(&cache->by_route, entry);
    vlist_remove(&cache->by_time, entry);
    drdp_format_addr1(&entry->address);
    drdp_format_addr2(&entry->route);
}

// Notes that the address is reached over the route. One entry for each address and each route.
void route_cache_touch(route_cache_t *cache, const drdp_addr_t *address, const drdp_addr_t *route, unsigned int now)
{
    route_cache_release_expired(cache, now);
    rce_t *entry = (rce_t *)vtree_lookup(&cache->by_address, address);
    rce_t *other = (rce_t *)vtree_lookup(&cache->by_route, route);
    rce_t *rce = entry;
    if (!entry && !other) {
        rce = (rce_t *)malloc(sizeof(rce_t));
        if (!rce)
            return;
        rce->address = *address;
        rce->route = *route;
        rce->expires = now + 300000;
        vlist_insert(&cache->by_time, rce);
        vtree_insert(&cache->by_address, rce);
        vtree_insert(&cache->by_route, rce);
    } else {
        if (rce && other && rce != other) {
            rce_destroy(cache, other);
            drdp_format_addr1(address);
            drdp_format_addr2(route);
            free(other);
            other = 0;
        }
        if (!rce)
            rce = other;
        if (drdp_addr_t_cmp(&rce->address, address) != 0) {
            vtree_remove(&cache->by_address, rce);
            rce->address = *address;
            vtree_insert(&cache->by_address, rce);
        } else if (drdp_addr_t_cmp(&rce->route, route) != 0) {
            vtree_remove(&cache->by_route, rce);
            rce->route = *route;
            vtree_insert(&cache->by_route, rce);
        }
        unsigned int expires = now + 300000;
        drdp_format_addr1(&rce->address);
        drdp_format_addr2(&rce->route);
        drdp_format_addr1(address);
        drdp_format_addr2(route);
        if (rce->expires != expires) {
            vlist_remove(&cache->by_time, rce);
            rce->expires = expires;
            vlist_insert(&cache->by_time, rce);
        }
    }
    drdp_format_addr1(&rce->address);
    drdp_format_addr2(&rce->route);
}

int rce_get_vnode_offset(int index)
{
    return index * sizeof(vnode_t);
}
