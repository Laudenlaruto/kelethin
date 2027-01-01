#include "drdptypes.h"

class vset_t;

typedef int (*vset_cmp_t)(const void *, const void *);

void vtree_init(vtree_t *, int, vset_cmp_t, int);
int vtree_get_size(vtree_t *);
void *vtree_lookup(const vtree_t *, const void *);
void vtree_insert(vtree_t *, void *);
void *vtree_remove(vtree_t *, void *);
void *vtree_remove_first(vtree_t *);

extern "C" void *malloc(__SIZE_TYPE__);
extern "C" void free(void *);
extern "C" void *memcpy(void *, const void *, __SIZE_TYPE__);

void vset_init(vset_t *a0, vset_cmp_t a1, int a2)
{
    vtree_init((vtree_t *)a0, a2, a1, 0);
}

int vset_get_size(vset_t *a0)
{
    return vtree_get_size((vtree_t *)a0);
}

int vset_contains(vset_t *a0, const void *a1)
{
    return vtree_lookup((vtree_t *)a0, a1) != 0;
}

int vset_add(vset_t *a0, const void *a1)
{
    vtree_t *t = (vtree_t *)a0;
    int r;
    if (vtree_lookup(t, a1)) {
        r = 0;
    } else {
        void *p = malloc(t->link + sizeof(vnode_t));
        r = -2;
        if (p) {
            memcpy(p, a1, t->link);
            vtree_insert(t, p);
            r = 0;
        }
    }
    return r;
}

int vset_remove(vset_t *set, const void *key)
{
    vtree_t *tree = (vtree_t *)set;
    void *item = vtree_lookup(tree, key);
    if (!item)
        return -1;
    vtree_remove(tree, item);
    free(item);
    return 0;
}

int vset_remove_first(vset_t *set, void *key)
{
    vtree_t *tree = (vtree_t *)set;
    void *item = vtree_remove_first(tree);
    if (!item)
        return -1;
    memcpy(key, item, tree->link);
    free(item);
    return 0;
}

void vset_remove_all(vset_t *a0)
{
    void *p;
    while ((p = vtree_remove_first((vtree_t *)a0)) != 0)
        free(p);
}
