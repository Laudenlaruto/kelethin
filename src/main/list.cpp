// Lists (main/ListSafeIterator) and the param stub (main/paramRunning).
#include "../ptrint.h"
#include "list.h"

int paramRunning()
{
    return 0;
}

// A list pointer is either null or inside the node pool.
#define CHECK_NODE(p)                                                                        \
    if ((p) && ((p) < nodes_007AD000 || &nodes_007AD000[0x17D0] < (p))) {                    \
        scePrintf("list integrity breach! %s:%d\n", file, line);                                                   \
        *(int *)0 = 0;                                                                       \
    }
// A list head / object pointer is null, in main RAM, or in the scratchpad.
#ifdef FAYDARK_PC
#define CHECK_DATA(p)               // any address will do here
#else
#define CHECK_DATA(p)                                                                        \
    if ((p) && (unsigned)(p) - 0x100000 > 0x7F00000 && (unsigned)(p) - 0x70000000 >= 0x4001) { \
        scePrintf("list integrity breach! %s:%d\n", file, line);                                                   \
        *(int *)0 = 0;                                                                       \
    }
#endif

void _listCheckAllIntegrity(const char *file, int line)
{
    for (int i = 0; i < 0x17D0; i++) {
        __listNode *n = &nodes_007AD000[i];
        CHECK_NODE(n->next);
        CHECK_DATA((uptrint)n->prev);
        CHECK_NODE(nodes_007AD000[i].partner);
        CHECK_DATA((uptrint)n->object);
    }
}

// Chains the node pool into the free list. Going through a local pointer keeps retail's `symbol + 0x1DC18` (lui/ori/addu)
// instead of folding the offset into the relocation.
void listInit()
{
    __listNode *nodes = nodes_007AD000;
    __listNode *p = &nodes[0x17CE];
    __listNode *q = &nodes[0x17CF];
    for (int i = 0x17CE; i >= 0; i--) {
        p->next = q;
        p--;
        q--;
    }
    nodes = nodes_007AD000;
    freeNodes = nodes;
    nodes[0x17CF].next = 0;
}

void listStartCopy()
{
    copyFrame++;
}

void listSetCopyObject(void *obj)
{
    copyObject = obj;
}

static inline __listNode *allocNode()
{
    __listNode *n = freeNodes;
    if (!n)
        return 0;
    freeNodes = n->next;
    n->flag = 0;
    return n;
}

static inline void pushFront(ListHead *head, __listNode *n)
{
    n->next = head->first;
    if (head->first)
        head->first->prev = n;
    n->prev = (__listNode *)head;
    head->first = n;
}

static inline void unlinkNode(__listNode *n)
{
    if (n->prev)
        n->prev->next = n->next;
    if (n->next)
        n->next->prev = n->prev;
}

void *listRemove(__listNode *n)
{
    void *obj = n->object;
    unlinkNode(n);
    __listNode *p = n->partner;
    if (p) {
        unlinkNode(p);
        p->next = freeNodes;
        freeNodes = p;
    }
    n->next = freeNodes;
    freeNodes = n;
    return obj;
}

// copying a list does not copy its nodes: the copy starts empty
ListHead::ListHead(const ListHead &other)
{
    first = 0;
}

void listDestroy(ListHead *head)
{
    __listNode *n = head->first;
    if (n) {
        __listNode *free = freeNodes;
        while (n) {
            __listNode *next = n->next;
            unlinkNode(n);
            __listNode *p = n->partner;
            if (p) {
                unlinkNode(p);
                p->next = free;
                free = p;
            }
            n->next = free;
            free = n;
            n = next;
        }
        freeNodes = free;
    }
}

__listNode *listLink(ListHead *head, void *obj)
{
    __listNode *n = allocNode();
    pushFront(head, n);
    n->object = obj;
    n->partner = 0;
    return n;
}

__listNode *listInsert(ListHead *head, __listNode *after, void *obj)
{
    __listNode *n = allocNode();
    n->object = obj;
    n->partner = 0;
    if (after) {
        n->prev = after;
        n->next = after->next;
        if (after->next)
            after->next->prev = n;
        after->next = n;
    } else {
        pushFront(head, n);
    }
    return n;
}

__listNode *listOnewayLink(ListHead *a, ListHead *b, void *obj)
{
    __listNode *n1 = allocNode();
    __listNode *n2 = allocNode();
    pushFront(a, n1);
    pushFront(b, n2);
    n1->object = obj;
    n1->partner = n2;
    n2->object = 0;
    n2->partner = n1;
    return n1;
}

void listMutualLink(ListHead *a, void *objA, ListHead *b, void *objB)
{
    __listNode *n1 = allocNode();
    __listNode *n2 = allocNode();
    pushFront(a, n1);
    pushFront(b, n2);
    n1->object = objB;
    n2->object = objA;
    n1->partner = n2;
    n2->partner = n1;
}

ListSafeIterator::ListSafeIterator(ListHead *head, int mask)
{
    __listNode *n = head->first;
    skip = mask;
    for (; n; n = n->next) {
        ListObject *o = (ListObject *)n->object;
        if (o && !(o->flags & skip))
            break;
    }
    if (!n) {
        fwd = 0;
        back = 0;
    } else {
        __listNode *after = n->next;
        back = n;
        fwd = after;
        if (after)
            after->prev = (__listNode *)this;
        back->next = (__listNode *)this;
    }
    obj = 0;
}

ListSafeIterator::~ListSafeIterator()
{
    if (fwd)
        fwd->prev = back;
    if (back)
        back->next = fwd;
}

void ListSafeIterator::next()
{
    __listNode *n = fwd;
    __listNode *old = n;
    for (; n; n = n->next) {
        ListObject *o = (ListObject *)n->object;
        if (o && !(o->flags & skip))
            break;
    }
    if (old) {
        old->prev = back;
        old = fwd;
    }
    back->next = old;
    if (n) {
        __listNode *after = n->next;
        back = n;
        fwd = after;
        if (after)
            after->prev = (__listNode *)this;
        back->next = (__listNode *)this;
    } else {
        fwd = 0;
        back = 0;
    }
}
