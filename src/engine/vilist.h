// Snowblind engine intrusive lists (Amiga-style: the list header doubles as the head and tail sentinels).
#ifndef VILIST_H
#define VILIST_H

#pragma interface

#include "../ptrint.h"

extern "C" unsigned int VIHashRefID(const char *name);

class VILNode {
public:
    VILNode *next;      // 0x00
    VILNode *prev;      // 0x04
    int pri;            // 0x08
    unsigned int id;    // 0x0C: VIHashRefID of the name

    VILNode();
    void Remove();
    void InsertAfter(VILNode *n);
    int Index() const;
    class VILList *List() const;
    void SetName(const char *name);
};

class VILList {
public:
    VILNode *head;      // 0x00
    VILNode *tail;      // 0x04: always 0
    VILNode *tailPred;  // 0x08

    VILList();
    ~VILList();
    void Init();
    void Reverse();
    void PriorityInsert(VILNode *n, int mode);
    void AddHead(VILNode *n);
    void AddTail(VILNode *n);
    VILNode *RemHead();
    VILNode *RemTail();
    int Length() const;
    int Index(VILNode *n) const;
    VILNode *Node(int i) const;
    VILNode *Find(const char *name) const;
    VILNode *Find(unsigned int id) const;
};

#ifdef VILIST_INLINE            // vililist.cpp, and the files in which retail expands them
KEPT inline VILNode::VILNode()
{
    next = 0;
    prev = 0;
}

// Unlinks the node (if it is in a list).
KEPT inline void VILNode::Remove()
{
    if (next && prev) {
        prev->next = next;
        next->prev = prev;
        next = 0;
        prev = 0;
    }
}

// Links the node after n (after the last node when n is the list's tail sentinel).
KEPT inline void VILNode::InsertAfter(VILNode *n)
{
    VILNode *nx = n->next;
    if (!nx) {
        n = n->prev;
        nx = n->next;
    }
    prev = n;
    next = nx;
    nx->prev = this;
    prev->next = this;
}

KEPT inline void VILList::AddHead(VILNode *n)
{
    if (n) {
        n->prev = (VILNode *)this;
        VILNode *h = head;
        n->next = h;
        h->prev = n;
        head = n;
    }
}

KEPT inline void VILList::AddTail(VILNode *n)
{
    if (n) {
        VILNode *p = tailPred;
        n->next = (VILNode *)&tail;
        n->prev = p;
        p->next = n;
        tailPred = n;
    }
}

KEPT inline int VILList::Length() const
{
    int n = 0;
    for (VILNode *p = head; p->next; p = p->next)
        n++;
    return n;
}
#endif

#endif
