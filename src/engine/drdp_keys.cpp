// srs/drdp: where the containers find the keys and nodes in their items, and comparisons.
#include "drdptypes.h"

struct connections_by_desired_flush_time_t;

struct message_seqnum_t;

extern "C" int memcmp(const void *a, const void *b, __SIZE_TYPE__ size);
void *vtree_remove(vtree_t *tree, void *item);
void vtree_insert(vtree_t *tree, void *item);
void connection_recalc_desired_flush_time(connection_t *connection);
void *vlist_remove_head(vlist_t *list);
void *vlist_peek_head(vlist_t *list);
void message_destroy(message_t *message);
unsigned short message_get_seqnum(const message_t *message);

int rce_get_vlink_offset(int index)
{
    return index == 0 ? MEMBER_OFFSET(rce_t, link) : -1;
}

int rte_get_key_offset(int index)
{
    return index == 0 ? MEMBER_OFFSET(route_entry_t, range) : -1;
}

void connections_by_desired_flush_time_resort(connections_by_desired_flush_time_t *connections, connection_t *connection)
{
    vtree_remove((vtree_t *)connections, connection);
    connection_recalc_desired_flush_time(connection);
    vtree_insert((vtree_t *)connections, connection);
}

int reset_endpoint_cmp(const reset_endpoint_t *a, const reset_endpoint_t *b)
{
    if (a->id > b->id)
        return 1;
    return a->id < b->id ? -1 : 0;
}

// Ranges that overlap are equal.
int uns64_range_t_cmp(const uns64_range_t *a, const uns64_range_t *b)
{
    if (a->last < b->first)
        return -1;
    return b->last < a->first;
}

int message_is_valid(const message_t *message)
{
    return memcmp(&message->magic, "MESSAGE", 4) == 0;
}

void message_seqnum_remove_thru(message_seqnum_t *messages, unsigned short seqnum)
{
    message_t *message;
    while ((message = (message_t *)vlist_peek_head((vlist_t *)messages)) && (short)(message_get_seqnum(message) - seqnum) < 0)
        message_destroy((message_t *)vlist_remove_head((vlist_t *)messages));
}
