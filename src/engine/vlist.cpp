// srs/vlist: doubly linked lists whose nodes lie inside the items, `link` bytes from their start.
#include "drdptypes.h"

typedef int (*vcompare_t)(const void *, const void *);

void *vlist_lookup(const vlist_t *list, void *key);
void *vlist_remove(vlist_t *list, void *item);

inline vlink_t *node_of(vlist_t *list, void *item)
{
    return (vlink_t *)((char *)item + list->link);
}

inline void *item_of(vlist_t *list, vlink_t *node)
{
    return node ? (char *)node - list->link : 0;
}

void vlist_init(vlist_t *list, int link, vcompare_t compare, int key)
{
    list->head = 0;
    list->tail = 0;
    list->size = 0;
    list->link = link;
    list->compare = compare;
    list->key = key - link;
}

void vlist_add_head(vlist_t *list, void *item)
{
    vlink_t *node = node_of(list, item);
    node->next = list->head;
    node->previous = 0;
    list->head = node;
    if (!list->tail)
        list->tail = node;
    if (node->next)
        node->next->previous = node;
    if (node->previous)
        node->previous->next = node;
    list->size++;
}

void vlist_add_tail(vlist_t *list, void *item)
{
    vlink_t *node = node_of(list, item);
    node->next = 0;
    node->previous = list->tail;
    list->tail = node;
    if (!list->head)
        list->head = node;
    if (node->next)
        node->next->previous = node;
    if (node->previous)
        node->previous->next = node;
    list->size++;
}

void vlist_replace(vlist_t *list, void *old, void *item)
{
    vlink_t *from = node_of(list, old);
    vlink_t *to = node_of(list, item);
    to->next = from->next;
    to->previous = from->previous;
    if (to->next == 0)
        list->tail = to;
    else
        to->next->previous = to;
    if (to->previous == 0)
        list->head = to;
    else
        to->previous->next = to;
}

void *vlist_remove_head(vlist_t *list)
{
    vlink_t *node = list->head;
    if (node) {
        list->head = node->next;
        if (!list->head)
            list->tail = 0;
        if (node->previous)
            node->previous->next = node->next;
        if (node->next)
            node->next->previous = node->previous;
        list->size--;
    }
    return node ? (char *)node - list->link : 0;
}

void *vlist_remove_tail(vlist_t *list)
{
    vlink_t *node = list->tail;
    if (node) {
        list->tail = node->previous;
        if (!list->tail)
            list->head = 0;
        if (node->previous)
            node->previous->next = node->next;
        if (node->next)
            node->next->previous = node->previous;
        list->size--;
    }
    return node ? (char *)node - list->link : 0;
}

int vlist_contains(vlist_t *list, void *item)
{
    vlink_t *wanted = node_of(list, item);
    for (vlink_t *node = list->head; node; node = node->next) {
        if (node == wanted)
            return 1;
    }
    return 0;
}

void *vlist_remove_by_key(vlist_t *list, void *key)
{
    void *item = vlist_lookup(list, key);
    if (item)
        vlist_remove(list, item);
    return 0;
}

void *vlist_peek_head(vlist_t *list)
{
    return item_of(list, list->head);
}

void *vlist_peek_tail(vlist_t *list)
{
    return item_of(list, list->tail);
}

void *vlist_get_next(vlist_t *list, void *item)
{
    vlink_t *next = node_of(list, item)->next;
    return next ? (char *)next - list->link : 0;
}

void *vlist_get_prev(vlist_t *list, void *item)
{
    vlink_t *previous = node_of(list, item)->previous;
    return previous ? (char *)previous - list->link : 0;
}

void *vlist_remove(vlist_t *list, void *item)
{
    vlink_t *node = node_of(list, item);
    if (node == list->head)
        return vlist_remove_head(list);
    if (node == list->tail)
        return vlist_remove_tail(list);
    if (node->previous)
        node->previous->next = node->next;
    if (node->next)
        node->next->previous = node->previous;
    list->size--;
    return (char *)node - list->link;
}

// After those that are not greater.
void vlist_insert(vlist_t *list, void *item)
{
    vlink_t *node = node_of(list, item);
    void *key = (char *)node + list->key;
    if (!list->head || list->compare(key, (char *)list->head + list->key) < 0) {
        vlist_add_head(list, item);
    } else if (list->compare((char *)list->tail + list->key, key) <= 0) {
        vlist_add_tail(list, item);
    } else {
        vlink_t *next = list->head->next;
        while (list->compare(key, (char *)next + list->key) >= 0)
            next = next->next;
        node->next = next;
        node->previous = next->previous;
        if (next)
            next->previous = node;
        if (node->previous)
            node->previous->next = node;
        list->size++;
    }
}
