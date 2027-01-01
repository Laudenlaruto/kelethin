// srs/VILList: the Snowblind engine's intrusive lists. The small methods are inline in vilist.h (retail
// inlines them into the others) and emitted here by #pragma implementation.
#pragma implementation "vilist.h"
#define VILIST_INLINE
#include "vilist.h"

// Left: retail keeps a second copy of `next` (move v1,a2) for the inlined Remove, and a different loop tail.
// Reverses the order of the nodes.
void VILList::Reverse()
{
    if (Length() < 2)
        return;
    for (VILNode *n = head->next; n->next;) {
        VILNode *next = n->next;
        n->Remove();
        AddHead(n);
        n = next;
    }
}

// Inserts n by priority (mode 0 before the first node with p->pri >= n->pri, mode 1 before the first with n->pri >= p->pri);
// at the tail when there is no such node.
void VILList::PriorityInsert(VILNode *n, int mode)
{
    for (VILNode *p = head; p->next; p = p->next) {
        switch (mode) {
        case 0:
            if (!(p->pri < n->pri)) {
                n->InsertAfter(p->prev);
                return;
            }
            break;
        case 1:
            if (!(n->pri < p->pri)) {
                n->InsertAfter(p->prev);
                return;
            }
            break;
        }
    }
    AddTail(n);
}

// Position of the node in its list.
int VILNode::Index() const
{
    int i = 0;
    for (const VILNode *n = this; n->prev->prev; n = n->prev)
        i++;
    return i;
}

// The list the node is in (the head sentinel, found by walking back).
VILList *VILNode::List() const
{
    const VILNode *n = this;
    while (n->prev)
        n = n->prev;
    return (VILList *)n;
}

void VILNode::SetName(const char *name)
{
    id = VIHashRefID(name);
}

VILList::VILList()
{
    Init();
}

VILList::~VILList()
{
}

void VILList::Init()
{
    head = (VILNode *)&tail;
    tail = 0;
    tailPred = (VILNode *)this;
}

VILNode *VILList::RemHead()
{
    VILNode *n = 0;
    if (head->next) {
        n = head;
        n->Remove();
    }
    return n;
}

VILNode *VILList::RemTail()
{
    VILNode *n = 0;
    if (tailPred->prev) {
        n = tailPred;
        n->Remove();
    }
    return n;
}

// Position of n in the list; -1 when it is not in it.
int VILList::Index(VILNode *n) const
{
    int i = 0;
    for (VILNode *p = head; p->next; p = p->next, i++)
        if (p == n)
            return i;
    return -1;
}

// The i-th node; 0 when there is none.
VILNode *VILList::Node(int i) const
{
    VILNode *p = head;
    for (int k = 0; k <= i && p->next; k++) {
        if (k == i)
            return p;
        p = p->next;
    }
    return 0;
}

VILNode *VILList::Find(const char *name) const
{
    return Find(VIHashRefID(name));
}

VILNode *VILList::Find(unsigned int id) const
{
    for (VILNode *p = head; p->next; p = p->next)
        if (p->id == id)
            return p;
    return 0;
}
