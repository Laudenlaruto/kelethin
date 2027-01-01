// The engine's plain doubly linked lists (srs/ll).
#include "linkedlist.h"

inline void unlink(lnode *node)
{
    if (node->next && node->previous) {
        node->previous->next = node->next;
        node->next->previous = node->previous;
        node->next = 0;
        node->previous = 0;
    }
}

void ll_remove(lnode *node)
{
    unlink(node);
}

void ll_insert_after(lnode *node, lnode *after)
{
    lnode *next = after->next;
    if (!next) {
        after = after->previous;
        next = after->next;
    }
    node->previous = after;
    node->next = next;
    node->next->previous = node;
    node->previous->next = node;
}

void ll_init(llist *list)
{
    list->head = (lnode *)&list->zero;
    list->zero = 0;
    list->last = (lnode *)list;
}

void ll_add_head(llist *list, lnode *node)
{
    if (node) {
        node->previous = (lnode *)list;
        node->next = list->head;
        node->next->previous = node;
        list->head = node;
    }
}

void ll_add_tail(llist *list, lnode *node)
{
    if (node) {
        node->previous = list->last;
        node->next = (lnode *)&list->zero;
        node->previous->next = node;
        list->last = node;
    }
}

lnode *ll_rem_head(llist *list)
{
    lnode *node = 0;
    if (list->head->next) {
        node = list->head;
        unlink(node);
    }
    return node;
}

lnode *ll_rem_tail(llist *list)
{
    lnode *node = 0;
    if (list->last->previous) {
        node = list->last;
        unlink(node);
    }
    return node;
}
