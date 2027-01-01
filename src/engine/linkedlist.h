// The engine's plain doubly linked lists (srs/ll). A list is two overlapping end nodes: its head is the first node's `previous`, its last field the last node's `next`.
#ifndef LINKEDLIST_H
#define LINKEDLIST_H

struct lnode {
    lnode *next;                // 0x00
    lnode *previous;            // 0x04
};

struct llist {
    lnode *head;                // 0x00
    lnode *zero;                // 0x04
    lnode *last;                // 0x08
};

void ll_init(llist *list);
void ll_insert_after(lnode *node, lnode *after);
void ll_remove(lnode *node);
void ll_add_head(llist *list, lnode *node);
void ll_add_tail(llist *list, lnode *node);
lnode *ll_rem_head(llist *list);
lnode *ll_rem_tail(llist *list);

#endif
