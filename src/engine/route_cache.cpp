// srs/route_cache: which address really stands behind another one, and until when.
#include "drdptypes.h"

extern "C" void free(void *p);
int rce_get_vnode_offset(int index);
int rce_get_vlink_offset(int index);
int rce_get_key_offset(int index);
int drdp_addr_t_cmp(const drdp_addr_t *a, const drdp_addr_t *b);
int uns32_cmp(const unsigned int *a, const unsigned int *b);
char *drdp_format_addr1(const drdp_addr_t *address);
char *drdp_format_addr2(const drdp_addr_t *address);
void vtree_init(vtree_t *tree, int link, vcompare_t compare, int key);
void *vtree_remove(vtree_t *tree, void *item);
void *vtree_lookup(const vtree_t *tree, const void *key);
void vlist_init(vlist_t *list, int link, vcompare_t compare, int key);
void vlist_insert(vlist_t *list, void *item);
void vlist_remove(vlist_t *list, void *item);
void *vlist_remove_head(vlist_t *list);
void *vlist_peek_head(vlist_t *list);

void route_cache_init(route_cache_t *cache)
{
    vtree_t *by_route = &cache->by_route;
    vtree_init(&cache->by_address, rce_get_vnode_offset(0), (vcompare_t)drdp_addr_t_cmp, rce_get_key_offset(0));
    vtree_init(by_route, rce_get_vnode_offset(1), (vcompare_t)drdp_addr_t_cmp, rce_get_key_offset(1));
    vlist_t *by_time = &cache->by_time;
    vlist_init(by_time, rce_get_vlink_offset(0), (vcompare_t)uns32_cmp, rce_get_key_offset(2));
}

void route_cache_release_expired(route_cache_t *cache, unsigned int now)
{
    rce_t *entry;
    while ((entry = (rce_t *)vlist_peek_head(&cache->by_time)) != 0 && (int)(entry->expires - now) <= 0) {
        drdp_format_addr1(&entry->address);
        drdp_format_addr2(&entry->route);
        vtree_remove(&cache->by_address, entry);
        vtree_remove(&cache->by_route, entry);
        vlist_remove_head(&cache->by_time);
        free(entry);
    }
}

// An entry that is used lives for another five minutes.
void route_cache_address_to_route(route_cache_t *cache, const drdp_addr_t *address, drdp_addr_t *route, unsigned int now)
{
    unsigned int expires = now + 300000;
    rce_t *entry = (rce_t *)vtree_lookup(&cache->by_address, address);
    if (!entry) {
        *route = *address;
    } else {
        *route = entry->route;
        if (entry->expires != expires) {
            vlist_remove(&cache->by_time, entry);
            entry->expires = expires;
            vlist_insert(&cache->by_time, entry);
        }
    }
}

void route_cache_route_to_address(route_cache_t *cache, const drdp_addr_t *route, drdp_addr_t *address, unsigned int now)
{
    unsigned int expires = now + 300000;
    rce_t *entry = (rce_t *)vtree_lookup(&cache->by_route, route);
    if (!entry) {
        *address = *route;
    } else {
        *address = entry->address;
        if (entry->expires != expires) {
            vlist_remove(&cache->by_time, entry);
            entry->expires = expires;
            vlist_insert(&cache->by_time, entry);
        }
    }
}
