// The route table (srs/route_table_update_range): a tree of address ranges.
#include "drdptypes.h"
extern "C" {
void _uassert(const char *expression, const char *filename, int lineno);
void *malloc(__SIZE_TYPE__ size);
void free(void *p);
}
void vtree_free(vtree_t *tree);
void *vtree_lookup(const vtree_t *tree, const void *key);
void *vtree_get_prev(vtree_t *tree, void *item);
void *vtree_get_next(vtree_t *tree, void *item);
void vtree_insert(vtree_t *tree, void *item);
void *vtree_remove(vtree_t *tree, void *item);

// Gives the range to another leader; -1 takes it away from everybody. Neighbours with the same leader become one entry.
void route_table_update_range(route_table_t *table, uns64_range_t *range, unsigned long leader)
{
    vtree_t *entries = &table->entries;
    route_entry_t *rte = (route_entry_t *)vtree_lookup(entries, range);
    if (!(rte != 0))
        _uassert("rte != 0", "../drdp/route_table.cpp", 45);
    if (!(rte->range.first <= range->first && range->last <= rte->range.last))
        _uassert("rte->range.lo <= range->lo && range->hi <= rte->range.hi", "../drdp/route_table.cpp", 47);
    if (rte->leader == leader)
        return;
    if (rte->range.first == range->first && rte->range.last == range->last) {
        if (leader == (unsigned long)-1) {
            vtree_remove(entries, rte);
            free(rte);
        } else {
            route_entry_t *prev = (route_entry_t *)vtree_get_prev(entries, rte);
            route_entry_t *next = (route_entry_t *)vtree_get_next(entries, rte);
            rte->leader = leader;
            if (prev && prev->range.last + 1 == range->first && prev->leader == leader) {
                vtree_remove(entries, prev);
                rte->range.first = prev->range.first;
                free(prev);
            }
            if (next && range->last + 1 == next->range.first && leader == next->leader) {
                vtree_remove(entries, next);
                rte->range.last = next->range.last;
                free(next);
            }
        }
    } else if (range->first == rte->range.first) {
        rte->range.first = range->last + 1;
        if (leader != (unsigned long)-1) {
            route_entry_t *prev = (route_entry_t *)vtree_get_prev(entries, rte);
            if (prev && prev->range.last + 1 == range->first && prev->leader == leader)
                prev->range.last = range->last;
            else {
                rte = (route_entry_t *)malloc(sizeof(route_entry_t));
                rte->range.first = range->first;
                rte->range.last = range->last;
                rte->leader = leader;
                vtree_insert(entries, rte);
            }
        }
    } else if (range->last == rte->range.last) {
        rte->range.last = range->first - 1;
        if (leader != (unsigned long)-1) {
            route_entry_t *next = (route_entry_t *)vtree_get_next(entries, rte);
            if (next && range->last == next->range.first - 1 && leader == next->leader)
                next->range.first = range->first;
            else {
                rte = (route_entry_t *)malloc(sizeof(route_entry_t));
                rte->range.first = range->first;
                rte->range.last = range->last;
                rte->leader = leader;
                vtree_insert(entries, rte);
            }
        }
    } else {
        route_entry_t *entry = (route_entry_t *)malloc(sizeof(route_entry_t));
        entry->range.first = range->last + 1;
        entry->range.last = rte->range.last;
        entry->leader = rte->leader;
        rte->range.last = range->first - 1;
        vtree_insert(entries, entry);
        if (leader != (unsigned long)-1) {
            rte = (route_entry_t *)malloc(sizeof(route_entry_t));
            rte->range.first = range->first;
            rte->range.last = range->last;
            rte->leader = leader;
            vtree_insert(entries, rte);
        }
    }
}

int rte_get_vnode_offset(int which)
{
    return which == 0 ? 0 : -1;
}

void route_table_destroy(route_table_t *table)
{
    vtree_free(&table->entries);
}

void route_table_update(route_table_t *table, unsigned long key, unsigned long value)
{
    uns64_range_t range;
    range.first = key;
    range.last = key;
    route_table_update_range(table, &range, value);
}

void route_table_update_block(route_table_t *table, unsigned long key, unsigned long value)
{
    uns64_range_t range;
    range.first = key;
    range.last = key + 0x7FF;
    route_table_update_range(table, &range, value);
}
