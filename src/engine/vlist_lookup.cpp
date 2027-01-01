// srs/vlist: vlist_lookup.

// The lists are sorted.
#include "drdptypes.h"
void *vlist_lookup(const vlist_t *list, void *key)
{
    vlink_t *node = list->head;
    while (node) {
        int order = list->compare(key, (char *)node + list->key);
        if (order < 0) {
            node = 0;
            break;
        }
        if (order == 0)
            break;
        node = node->next;
    }
    return node ? (char *)node - list->link : 0;
}
