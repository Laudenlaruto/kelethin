// srs/vtree: red-black trees whose nodes lie inside the items, `link` bytes from their start.
#include "drdptypes.h"

typedef int (*vcompare_t)(const void *, const void *);

extern "C" {
void _uassert(const char *expression, const char *filename, int lineno);
void free(void *p);
}
void *vtree_lookup(const vtree_t *tree, const void *key);

// The node of an item and the item of a node. The end of the tree is `nil` as a node and 0 as an item.
#define VNODE(tree, item) ((item) == 0 ? &(tree)->nil : (vnode_t *)((char *)(item) + (tree)->link))
#define VITEM(tree, node) ((node) == &(tree)->nil ? 0 : (void *)((char *)(node) - (tree)->link))

void vtree_init(vtree_t *tree, int link, vcompare_t compare, int key)
{
    tree->size = 0;
    tree->link = link;
    tree->key = key - link;
    tree->compare = compare;
    tree->root = &tree->nil;
    tree->nil.color = 0;
    tree->nil.parent = &tree->nil;
    tree->nil.child[0] = &tree->nil;
    tree->nil.child[1] = &tree->nil;
}

int vtree_get_size(vtree_t *tree)
{
    return tree->size;
}

// Whether both children name the node as their parent, all the way down.
int vtree_validate_node(vtree_t *tree, vnode_t *node)
{
    if (node->child[0] != &tree->nil) {
        if (node->child[0]->parent != node)
            return 0;
        if (!vtree_validate_node(tree, node->child[0]))
            return 0;
    }
    if (node->child[1] != &tree->nil) {
        if (node->child[1]->parent != node)
            return 0;
        if (!vtree_validate_node(tree, node->child[1]))
            return 0;
    }
    return 1;
}

// The number of black nodes down to the leaves (both sides are counted, for the check of the tree).
int vtree_get_bh(vtree_t *tree, vnode_t *node)
{
    int result;
    if (node == &tree->nil) {
        result = 0;
    } else {
        int heights[2];
        heights[0] = vtree_get_bh(tree, node->child[0]);
        heights[1] = vtree_get_bh(tree, node->child[1]);
        result = heights[0] + (node->child[0]->color == 0);
    }
    return result;
}

int vtree_validate(vtree_t *tree)
{
    vnode_t *root = tree->root;
    if (root->parent != &tree->nil)
        return 0;
    if (!vtree_validate_node(tree, root))
        return 0;
    return 1;
}

int vtree_validate_bh(vtree_t *tree)
{
    if (tree->root->parent != &tree->nil)
        return 0;
    if (!vtree_validate_node(tree, tree->root))
        return 0;
    vtree_get_bh(tree, tree->root);
    return 1;
}

// At the end of a branch, red.
void vtree_insert_raw(vtree_t *tree, void *element)
{
    vnode_t *node = VNODE(tree, element);
    node->parent = &tree->nil;
    node->child[0] = &tree->nil;
    node->child[1] = &tree->nil;
    node->color = 1;
    if (tree->root == &tree->nil) {
        tree->root = node;
    } else {
        vnode_t *parent = tree->root;
        int side;
        for (;;) {
            side = tree->compare((char *)node + tree->key, (char *)parent + tree->key) >= 0;
            if (parent->child[side] == &tree->nil)
                break;
            parent = parent->child[side];
        }
        parent->child[side] = node;
        node->parent = parent;
    }
}

void vtree_replace_x_with_y(vtree_t *tree, vnode_t *x, vnode_t *y)
{
    y->parent = x->parent;
    if (x->parent == &tree->nil)
        tree->root = y;
    else if (x == x->parent->child[0])
        x->parent->child[0] = y;
    else
        x->parent->child[1] = y;
}

// The child on the other side takes the node's place, the node goes down to `side`.
void vtree_rotate(vtree_t *tree, vnode_t *node, int side)
{
    vnode_t *child = node->child[side ^ 1];
    vnode_t *moved = child->child[side];
    node->child[side ^ 1] = moved;
    if (moved != &tree->nil)
        moved->parent = node;
    vtree_replace_x_with_y(tree, node, child);
    child->child[side] = node;
    node->parent = child;
}

int vtree_contains(vtree_t *tree, void *element)
{
    vnode_t *node;
    if (element == 0)
        node = &tree->nil;
    else
        node = (vnode_t *)((char *)element + tree->link);
    if (!element)
        _uassert("element != 0", "../drdp/vtree.cpp", 283);
    return vtree_lookup(tree, (char *)node + tree->key) != 0;
}

void vtree_insert(vtree_t *tree, void *element)
{
    vnode_t *node = VNODE(tree, element);
    if (!(element != 0))
        _uassert("element != 0", "../drdp/vtree.cpp", 215);
    vtree_insert_raw(tree, element);
    while (tree->root != node && node->parent->color != 0) {
        int side = node->parent != node->parent->parent->child[0];
        vnode_t *uncle = node->parent->parent->child[side ^ 1];
        if (uncle->color != 0) {
            node->parent->color = 0;
            uncle->color = 0;
            node->parent->parent->color = 1;
            node = node->parent->parent;
        } else {
            if (node == node->parent->child[side ^ 1]) {
                node = node->parent;
                vtree_rotate(tree, node, side);
            }
            node->parent->color = 0;
            node->parent->parent->color = 1;
            vtree_rotate(tree, node->parent->parent, side ^ 1);
        }
    }
    tree->root->color = 0;
    tree->size++;
}

// The neighbour of an item: 1 for the next, 0 for the previous.
void *vtree_iterate(vtree_t *tree, void *element, int side)
{
    vnode_t *node = VNODE(tree, element);
    if (!(element != 0))
        _uassert("element != 0", "../drdp/vtree.cpp", 331);
    if (node->child[side] == &tree->nil) {
        vnode_t *parent = node->parent;
        while (parent != &tree->nil && parent->child[side] == node) {
            node = parent;
            parent = node->parent;
        }
        node = parent;
    } else {
        node = node->child[side];
        while (node->child[side ^ 1] != &tree->nil)
            node = node->child[side ^ 1];
    }
    return VITEM(tree, node);
}

void vtree_remove_fixup(vtree_t *tree, vnode_t *node)
{
    while (node != tree->root && node->color == 0) {
        int side = node == node->parent->child[1];
        vnode_t *sibling = node->parent->child[side ^ 1];
        if (sibling->color != 0) {
            sibling->color = 0;
            node->parent->color = 1;
            vtree_rotate(tree, node->parent, side);
            sibling = node->parent->child[side ^ 1];
        }
        if (sibling->child[side]->color == 0 && sibling->child[side ^ 1]->color == 0) {
            sibling->color = 1;
            node = node->parent;
        } else {
            if (sibling->child[side ^ 1]->color == 0) {
                sibling->child[side]->color = 0;
                sibling->color = 1;
                vtree_rotate(tree, sibling, side ^ 1);
                sibling = node->parent->child[side ^ 1];
            }
            sibling->color = node->parent->color;
            node->parent->color = 0;
            sibling->child[side ^ 1]->color = 0;
            vtree_rotate(tree, node->parent, side);
            node = tree->root;
        }
    }
    node->color = 0;
}

void *vtree_remove(vtree_t *tree, void *element)
{
    vnode_t *node = VNODE(tree, element);
    vnode_t *out;
    vnode_t *child;
    if (!(element != 0))
        _uassert("element != 0", "../drdp/vtree.cpp", 365);
    if (node->child[0] == &tree->nil || node->child[1] == &tree->nil)
        out = node;
    else
        out = VNODE(tree, vtree_iterate(tree, VITEM(tree, node), 1));
    if (out->child[0] != &tree->nil)
        child = out->child[0];
    else
        child = out->child[1];
    vtree_replace_x_with_y(tree, out, child);
    if (out->color == 0)
        vtree_remove_fixup(tree, child);
    if (out != node) {
        out->child[0] = node->child[0];
        out->color = node->color;
        out->child[1] = node->child[1];
        vtree_replace_x_with_y(tree, node, out);
        node->child[0]->parent = out;
        node->child[1]->parent = out;
    }
    tree->size--;
    return element;
}

void *vtree_remove_by_key(vtree_t *tree, void *key)
{
    void *item = vtree_lookup(tree, key);
    if (item)
        vtree_remove(tree, item);
    return item;
}

void *vtree_lookup(const vtree_t *tree, const void *key)
{
    vnode_t *node = tree->root;
    while (node != &tree->nil) {
        int result = tree->compare(key, (char *)node + tree->key);
        if (result < 0) {
            node = node->child[0];
            continue;
        }
        if (result > 0) {
            node = node->child[1];
            continue;
        }
        break;
    }
    return node != &tree->nil ? (char *)node - tree->link : 0;
}

void *vtree_peek_end(vtree_t *tree, int end)
{
    vnode_t *node = tree->root;
    if (node != &tree->nil) {
        while (node->child[end] != &tree->nil)
            node = node->child[end];
        if (node != &tree->nil)
            return (char *)node - tree->link;
    }
    return 0;
}

void *vtree_peek_first(vtree_t *tree)
{
    vnode_t *node = tree->root;
    if (node != &tree->nil) {
        while (node->child[0] != &tree->nil)
            node = node->child[0];
        if (node != &tree->nil)
            return (char *)node - tree->link;
    }
    return 0;
}

void *vtree_peek_last(vtree_t *tree)
{
    vnode_t *node = tree->root;
    if (node != &tree->nil) {
        while (node->child[1] != &tree->nil)
            node = node->child[1];
        if (node != &tree->nil)
            return (char *)node - tree->link;
    }
    return 0;
}

void *vtree_remove_end(vtree_t *tree, int end)
{
    void *item = vtree_peek_end(tree, end);
    if (item)
        vtree_remove(tree, item);
    return item;
}

void *vtree_remove_first(vtree_t *tree)
{
    void *item = vtree_peek_first(tree);
    if (item)
        vtree_remove(tree, item);
    return item;
}

void *vtree_remove_last(vtree_t *tree)
{
    void *item = vtree_peek_last(tree);
    if (item)
        vtree_remove(tree, item);
    return item;
}

void *vtree_get_prev(vtree_t *tree, void *element)
{
    return vtree_iterate(tree, element, 0);
}

void *vtree_get_next(vtree_t *tree, void *element)
{
    return vtree_iterate(tree, element, 1);
}

// 0 if the item is between the two keys.
int vtree_vnode_range_cmp(vtree_t *tree, void *from, void *to, vnode_t *node)
{
    int result = tree->compare(from, (char *)node + tree->key);
    if (result <= 0)
        result = tree->compare(to, (char *)node + tree->key) < 0 ? -1 : 0;
    return result;
}

void *vtree_iterate_in_range(vtree_t *tree, void *from, void *to, void *element, int side)
{
    void *item = vtree_iterate(tree, element, side);
    if (item != 0) {
        if (vtree_vnode_range_cmp(tree, from, to, VNODE(tree, item)) != 0)
            item = 0;
    }
    return item;
}

void *vtree_peek_end_in_range(vtree_t *tree, void *from, void *to, int side);

void *vtree_peek_first_in_range(vtree_t *tree, void *from, void *to)
{
    return vtree_peek_end_in_range(tree, from, to, 0);
}

void *vtree_peek_last_in_range(vtree_t *tree, void *from, void *to)
{
    return vtree_peek_end_in_range(tree, from, to, 1);
}

// The first (0) or the last (1) item between the two keys.
void *vtree_peek_end_in_range(vtree_t *tree, void *from, void *to, int side)
{
    vnode_t *node = tree->root;
    while (node != &tree->nil) {
        int result = vtree_vnode_range_cmp(tree, from, to, node);
        if (result < 0) {
            node = node->child[0];
            continue;
        }
        if (result > 0) {
            node = node->child[1];
            continue;
        }
        void *item = node != &tree->nil ? (char *)node - tree->link : 0;
        while ((item = vtree_iterate_in_range(tree, from, to, item, side)) != 0)
            node = (vnode_t *)((char *)item + tree->link);
        break;
    }
    return node != &tree->nil ? (char *)node - tree->link : 0;
}

void *vtree_get_prev_in_range(vtree_t *tree, void *from, void *to, void *element)
{
    return vtree_iterate_in_range(tree, from, to, element, 0);
}

void *vtree_get_next_in_range(vtree_t *tree, void *from, void *to, void *element)
{
    return vtree_iterate_in_range(tree, from, to, element, 1);
}

void vtree_vnode_free(vtree_t *tree, vnode_t *node);

void vtree_free(vtree_t *tree)
{
    vnode_t *root = tree->root;
    if (root != &tree->nil) {
        vtree_vnode_free(tree, root->child[0]);
        vtree_vnode_free(tree, root->child[1]);
        free((char *)root - tree->link);
    }
}

void vtree_vnode_free(vtree_t *tree, vnode_t *node)
{
    if (node != &tree->nil) {
        vtree_vnode_free(tree, node->child[0]);
        vtree_vnode_free(tree, node->child[1]);
        free((char *)node - tree->link);
    }
}
