// srs/route_table: which leader is responsible for which range of endpoints.
#include "drdptypes.h"

extern "C" void *malloc(__SIZE_TYPE__ size);
int uns64_range_t_cmp(const uns64_range_t *a, const uns64_range_t *b);
void vtree_init(vtree_t *tree, int link, int (*compare)(const void *, const void *), int key);
void vtree_insert(vtree_t *tree, void *item);
void *vtree_lookup(const vtree_t *tree, const void *key);

// One range over everything, which nobody has yet.
void route_table_init(route_table_t *table, unsigned long first, unsigned long last)
{
    vtree_init(&table->entries, 0, (int (*)(const void *, const void *))uns64_range_t_cmp, MEMBER_OFFSET(route_entry_t, range));
    table->range.first = first;
    table->range.last = last;
    route_entry_t *entry = (route_entry_t *)malloc(sizeof(route_entry_t));
    entry->range = table->range;
    entry->leader = 0;
    vtree_insert(&table->entries, entry);
}

int route_table_find(route_table_t *table, unsigned long id, unsigned long *leader)
{
    uns64_range_t range;
    range.first = id;
    range.last = id;
    if (id < table->range.first || id > table->range.last)
        return -1;
    route_entry_t *entry = (route_entry_t *)vtree_lookup(&table->entries, &range);
    if (!entry) {
        *leader = -1;
    } else {
        if (!entry->leader)
            return -1;
        *leader = entry->leader;
    }
    return 0;
}
