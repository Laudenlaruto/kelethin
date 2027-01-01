// srs/close_set: the connections that were closed lately, by key and by age.
#include "drdptypes.h"

struct close_key_t {
    unsigned long id;           // 0x00
    unsigned int instance;      // 0x08
};

struct close_t {
    vnode_t node;               // 0x00
    vlink_t link;               // 0x10
    close_key_t key;            // 0x18
    unsigned int time;          // 0x28
    const char *file;           // 0x2C
    int line;                   // 0x30
};

struct buffer_t;

extern "C" {
void *malloc(__SIZE_TYPE__ size);
void free(void *p);
}
void vtree_insert(vtree_t *tree, void *item);
void vlist_insert(vlist_t *list, void *item);
int vlist_get_size(vlist_t *list);
void buffer_read_uns64(buffer_t *buffer, unsigned long *value);
void buffer_read_uns32(buffer_t *buffer, unsigned int *value);
void buffer_read_offset_uns32(buffer_t *buffer, unsigned int *value, unsigned int base);
void buffer_append_uns64(buffer_t *buffer, unsigned long value);
void buffer_append_uns32(buffer_t *buffer, unsigned int value);
void buffer_append_offset_uns32(buffer_t *buffer, unsigned int value, unsigned int base);
void vtree_init(vtree_t *tree, int link, int (*compare)(const void *, const void *), int key);
void vlist_init(vlist_t *list, int link, int (*compare)(const void *, const void *), int key);
void *vtree_lookup(const vtree_t *tree, const void *key);
void *vtree_remove(vtree_t *tree, void *item);
void *vlist_remove_head(vlist_t *list);
void *vlist_peek_head(vlist_t *list);
char *drdp_format_endpoint1(unsigned long id);
int close_get_vnode_offset(int index);
int close_get_vlink_offset(int index);
int close_get_key_offset(int index);
int uns32_cmp(const unsigned int *a, const unsigned int *b);

void close_set_release_expired(close_set_t *set, unsigned int now);

int close_key_t_cmp(const close_key_t *a, const close_key_t *b)
{
    int result;
    if (a->id > b->id)
        result = 1;
    else if (a->id < b->id)
        result = -1;
    else if (a->instance > b->instance)
        result = 1;
    else if (a->instance < b->instance)
        result = -1;
    else
        result = 0;
    return result;
}

void close_set_init(close_set_t *set)
{
    vtree_init(&set->tree, close_get_vnode_offset(0), (int (*)(const void *, const void *))close_key_t_cmp, close_get_key_offset(0));
    vlist_t *list = &set->list;
    vlist_init(list, close_get_vlink_offset(0), (int (*)(const void *, const void *))uns32_cmp, close_get_key_offset(1));
}

int close_set_lookup(close_set_t *set, unsigned long id, unsigned int instance)
{
    close_key_t key;
    key.id = id;
    key.instance = instance;
    return vtree_lookup(&set->tree, &key) != 0;
}

int close_get_vlink_offset(int index)
{
    return index == 0 ? MEMBER_OFFSET(close_t, link) : -1;
}

// Two minutes are remembered.
int close_set_insert(close_set_t *set, unsigned long id, unsigned int instance, unsigned int time, unsigned int now, const char *file, int line)
{
    unsigned int expires = time + 120000;
    close_set_release_expired(set, now);
    if ((int)(expires - now) >= 0) {
        close_t *closed = (close_t *)malloc(sizeof(close_t));
        if (!closed)
            return -2;
        closed->key.id = id;
        closed->key.instance = instance;
        closed->time = expires;
        closed->file = file;
        closed->line = line;
        vlist_insert(&set->list, closed);
        vtree_insert(&set->tree, closed);
        drdp_format_endpoint1(closed->key.id);
    }
    return 0;
}

int close_set_create_buffer(close_set_t *set, buffer_t *buffer, unsigned int now)
{
    unsigned long count;
    buffer_read_uns64(buffer, &count);
    for (unsigned long i = 0; i < count; i++) {
        close_t *closed = (close_t *)malloc(sizeof(close_t));
        if (!closed)
            return -2;
        buffer_read_uns64(buffer, &closed->key.id);
        buffer_read_uns32(buffer, &closed->key.instance);
        buffer_read_offset_uns32(buffer, &closed->time, now);
        vlist_insert(&set->list, closed);
        vtree_insert(&set->tree, closed);
    }
    return 0;
}

void close_set_destroy_buffer(close_set_t *set, buffer_t *buffer, unsigned int now)
{
    close_t *closed;
    if (buffer)
        buffer_append_uns64(buffer, vlist_get_size(&set->list));
    while ((closed = (close_t *)vlist_remove_head(&set->list)) != 0) {
        if (buffer) {
            buffer_append_uns64(buffer, closed->key.id);
            buffer_append_uns32(buffer, closed->key.instance);
            buffer_append_offset_uns32(buffer, closed->time, now);
        }
        free(closed);
    }
    vtree_init(&set->tree, close_get_vnode_offset(0), (int (*)(const void *, const void *))close_key_t_cmp, close_get_key_offset(0));
}

// Forgets the ones whose time is up.
void close_set_release_expired(close_set_t *set, unsigned int now)
{
    close_t *item;
    while ((item = (close_t *)vlist_peek_head(&set->list)) && (int)(item->time - now) <= 0) {
        drdp_format_endpoint1(item->key.id);
        vtree_remove(&set->tree, item);
        vlist_remove_head(&set->list);
        free(item);
    }
}

int close_get_key_offset(int index)
{
    int offset = -1;
    switch (index) {
    case 0:
        offset = MEMBER_OFFSET(close_t, key);
        break;
    case 1:
        offset = MEMBER_OFFSET(close_t, time);
        break;
    }
    return offset;
}
