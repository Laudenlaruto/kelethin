// Snowblind container templates. Only the members whose code does not depend on more than these layouts
// are defined here; each unit instantiates the ones retail emitted in it.
#ifndef VICONTAINERS_H
#define VICONTAINERS_H

#include "../ptrint.h"
#include "placementnew.h"

template <class T> class VIPool {
public:
    VIPool();
    ~VIPool();
    T &operator[](int i) const { return slots[i].item; }
    int Size() const;
    int Begin() const;
    int End() const;
    int Init(int n);
    int Init(const VIPool &other);
    int Clear();
    int Allocate();
    int LinkFreeChain(int first);
    int Add(const T &value);
    int Erase(int i);
    int Add();
    int Insert(const T &value, int before);
    int MoveToLast(int i);
    int DestroyPool();
    int Next(int it) const;
    int Prev(int it) const;

    // Retail reloads `slots` after every store to prev and after none to next, which only a union's member gives. prev is the member
    // that means something else (-2) in a free slot. (Accepted by the project's owner, 2026-12-28.)
    struct Slot { T item; int next; union { int prev; int freeMark; }; };

    int count;       // 0x00
    int capacity;    // 0x04
    Slot *slots;     // 0x08
    int freeHead;    // 0x0C
    int head;        // 0x10
    int tail;        // 0x14
};

template <class T> VIPool<T>::VIPool()
{
    count = 0;
    capacity = 0;
    slots = 0;
    freeHead = -1;
    head = -1;
    tail = -1;
}

template <class T> VIPool<T>::~VIPool()
{
    if (slots) {
        DestroyPool();
        if (slots)
            delete[] slots;
    }
}

template <class T> int VIPool<T>::Init(int n)
{
    if (Clear() < 0)
        return -1;
    capacity = n;
    return Allocate() < 0 ? -1 : 0;
}

template <class T> int VIPool<T>::Init(const VIPool<T> &other)
{
    Clear();
    capacity = other.capacity;
    if (Allocate() < 0)
        return -1;
    int i;
    for (i = other.Begin(); i != other.End(); i = other.Next(i))
        new (&slots[i]) Slot(other.slots[i]);
    count = other.count;
    freeHead = other.freeHead;
    head = other.head;
    tail = other.tail;
    for (i = other.freeHead; i != -1; i = slots[i].next) {
        slots[i].next = other.slots[i].next;
        slots[i].freeMark = -2;
    }
    return 0;
}

template <class T> int VIPool<T>::Clear()
{
    if (slots) {
        DestroyPool();
        if (slots)
            delete[] slots;
    }
    count = 0;
    capacity = 0;
    slots = 0;
    freeHead = -1;
    head = -1;
    tail = -1;
    return 0;
}

template <class T> int VIPool<T>::Allocate()
{
    if (capacity) {
        if (!slots) {
            // Raw storage: retail constructs nothing here, even where T has a constructor.
            slots = (Slot *)new char[capacity * sizeof(Slot)];
            if (!slots)
                return -1;
        } else {
            Slot *grown = (Slot *)new char[capacity * sizeof(Slot)];
            if (!grown)
                return -1;
            for (int i = 0; i < count; i++)
                new (&grown[i]) Slot(slots[i]);
#ifdef VIPOOL_CALL_DESTROYPOOL
            if (DestroyPool() < 0)
                return -1;
#else
            // DestroyPool(), as retail inlined it here.
            for (int j = Begin(); j != End(); j = Next(j))
                ;
#endif
            if (slots)
                delete[] slots;
            slots = grown;
        }
        if (LinkFreeChain(count) < 0)
            return -1;
    }
    return 0;
}

template <class T> int VIPool<T>::LinkFreeChain(int first)
{
    freeHead = first;
    if (first >= capacity) {
        freeHead = -1;
    } else {
        int i;
        for (i = first; i < capacity - 1; i++) {
            slots[i].next = i + 1;
            slots[i].freeMark = -2;
        }
        slots[i].next = -1;
        slots[i].freeMark = -2;
    }
    return 0;
}

template <class T> int VIPool<T>::Add(const T &value)
{
    if (freeHead == -1) {
        if (!capacity)
            capacity = 1;
        else
            capacity *= 2;
        if (Allocate() < 0)
            return -1;
    }
    new (&slots[freeHead].item) T(value);
    slots[freeHead].prev = tail;
    if (tail != -1)
        slots[tail].next = freeHead;
    else
        tail = head = freeHead;
    tail = freeHead;
    freeHead = slots[tail].next;
    slots[tail].next = -1;
    count++;
    return tail;
}

template <class T> int VIPool<T>::Add()
{
    if (freeHead == -1) {
        if (!capacity)
            capacity = 1;
        else
            capacity *= 2;
        if (Allocate() < 0)
            return -1;
    }
    new (&slots[freeHead].item) T;
    slots[freeHead].prev = tail;
    if (tail != -1)
        slots[tail].next = freeHead;
    else
        tail = head = freeHead;
    tail = freeHead;
    freeHead = slots[tail].next;
    slots[tail].next = -1;
    count++;
    return tail;
}

template <class T> int VIPool<T>::Insert(const T &value, int before)
{
    if (before == End())
        return Add(value);
    if (freeHead == -1) {
        if (!capacity)
            capacity = 1;
        else
            capacity *= 2;
        if (Allocate() < 0)
            return -1;
    }
    new (&slots[freeHead].item) T(value);
    int i = freeHead;
    freeHead = slots[i].next;
    slots[i].prev = slots[before].prev;
    slots[i].next = before;
    if (before != head)
        slots[slots[before].prev].next = i;
    else
        head = i;
    slots[before].prev = i;
    count++;
    return i;
}

template <class T> int VIPool<T>::MoveToLast(int i)
{
    if (slots[i].next != -1)
        slots[slots[i].next].prev = slots[i].prev;
    else
        tail = slots[i].prev;
    if (slots[i].prev != -1)
        slots[slots[i].prev].next = slots[i].next;
    else
        head = slots[i].next;
    slots[i].prev = tail;
    if (tail != -1)
        slots[tail].next = i;
    else
        head = tail = i;
    tail = i;
    slots[i].next = -1;
    return i;
}

template <class T> int VIPool<T>::Erase(int i)
{
    int next = slots[i].next;
    if (next != -1)
        slots[next].prev = slots[i].prev;
    else
        tail = slots[i].prev;
    int prev = slots[i].prev;
    if (prev != -1)
        slots[prev].next = slots[i].next;
    else
        head = slots[i].next;
    slots[i].next = freeHead;
    slots[i].freeMark = -2;
    freeHead = i;
    count--;
    if (next != -1)
        return next;
    return End();
}


template <class T> int VIPool<T>::Size() const
{
    return count;
}

// Retail inlined the iterators into DestroyPool() in some units.
#ifdef VIPOOL_INLINE_ITERATORS
#define VIPOOL_ITERATOR_INLINE inline
#define VIPOOL_INLINE_END
#else
#define VIPOOL_ITERATOR_INLINE
#endif

template <class T> VIPOOL_ITERATOR_INLINE int VIPool<T>::Begin() const
{
    if (head == -1)
        return End();
    return head;
}

// Retail inlined End() into Next() in some units.
#ifdef VIPOOL_INLINE_END
#define VIPOOL_END_INLINE inline
#else
#define VIPOOL_END_INLINE
#endif

template <class T> VIPOOL_END_INLINE int VIPool<T>::End() const
{
    return 0x7FFFFFFF;
}

// Or both into DestroyPool(), but not Begin().
#ifdef VIPOOL_INLINE_NEXT
#define VIPOOL_NEXT_INLINE inline
#else
#define VIPOOL_NEXT_INLINE VIPOOL_ITERATOR_INLINE
#endif

template <class T> VIPOOL_NEXT_INLINE int VIPool<T>::Next(int it) const
{
    if (slots[it].next != -1)
        return slots[it].next;
    return End();
}

template <class T> int VIPool<T>::Prev(int it) const
{
    if (it != End())
        return slots[it].prev;
    return tail;
}

template <class T> int VIPool<T>::DestroyPool()
{
    for (int i = Begin(); i != End();) {
        int j = i;
        i = Next(i);
        (*this)[j].~T();
    }
    return 0;
}

// A position in the list (what Begin and Next give) is the node's address, 0x7FFFFFFF behind the last one.
template <class T> class VIList {
public:
    struct Node {
        Node() {}
        Node(const T &i) : item(i) {}
        T item;
        Node *next, *prev;
    };

    VIList();
    ~VIList();
    ptrint Add(const T &item);
    ptrint Add(); // default-constructed item
    ptrint Erase(ptrint it);
    int Init();
    ptrint Insert(const T &item, ptrint before);
    int Clear();
    ptrint Begin() const;
    int Size() const;
    ptrint Next(ptrint it) const;
    ptrint End() const;
    T &operator[](ptrint it) const { return ((Node *)it)->item; }

    int count;       // 0x00
    Node *head;      // 0x04
    Node *tail;      // 0x08
};

// VILIST_EXTERN: a file in which retail calls the members of VIList that the compiler would expand if it saw them: their copies are in other
// files. (On the PC they are always seen.)
#if !defined(VILIST_EXTERN) || defined(FAYDARK_PC)
#ifdef VILIST_INLINE_END
#define VILIST_END_INLINE inline
#else
#define VILIST_END_INLINE
#endif

template <class T> VILIST_END_INLINE ptrint VIList<T>::End() const
{
    return 0x7FFFFFFF;
}

template <class T> VIList<T>::VIList()
{
    count = 0;
    head = 0;
    tail = 0;
}

template <class T> VIList<T>::~VIList()
{
    Clear();
}

template <class T> ptrint VIList<T>::Add(const T &item)
{
    // Raw storage and a placement new, as in VIArray.
    Node *n = new (operator new(sizeof(Node))) Node(item);
    if (!n)
        return -1;
    n->next = 0;
    n->prev = tail;
    if (tail)
        tail->next = n;
    tail = n;
    if (!head)
        head = n;
    count++;
    return (ptrint)tail;
}

template <class T> ptrint VIList<T>::Add()
{
    Node *n = new (operator new(sizeof(Node))) Node;
    if (!n)
        return -1;
    n->next = 0;
    n->prev = tail;
    if (tail)
        tail->next = n;
    tail = n;
    if (!head)
        head = n;
    count++;
    return (ptrint)tail;
}

template <class T> int VIList<T>::Init()
{
    if (Clear() < 0)
        return -1;
    return 0;
}

template <class T> ptrint VIList<T>::Insert(const T &item, ptrint before)
{
    if (before == End())
        return Add(item);
    Node *n = new (operator new(sizeof(Node))) Node(item);
    if (!n)
        return -1;
    Node *at = (Node *)before;
    n->prev = at->prev;
    n->next = at;
    if (at != head)
        at->prev->next = n;
    else
        head = n;
    at->prev = n;
    count++;
    return 0;
}

// Retail inlined End() into Erase().
template <class T> ptrint VIList<T>::Erase(ptrint it)
{
    Node *n = (Node *)it;
    Node *next = n->next;
    if (next)
        next->prev = n->prev;
    else
        tail = n->prev;
    if (n->prev)
        n->prev->next = n->next;
    else
        head = n->next;
    delete n;
    count--;
    return next ? (ptrint)next : End();
}

template <class T> int VIList<T>::Clear()
{
    while (head) {
        Node *next = head->next;
        delete head;
        head = next;
    }
    count = 0;
    head = 0;
    tail = 0;
    return 0;
}

template <class T> ptrint VIList<T>::Begin() const
{
    if (!head)
        return End();
    return (ptrint)head;
}

template <class T> int VIList<T>::Size() const
{
    return count;
}

template <class T> ptrint VIList<T>::Next(ptrint it) const
{
    Node *next = ((Node *)it)->next;
    return next ? (ptrint)next : 0x7FFFFFFF;
}
#endif // VILIST_EXTERN

template <class T> class VIArray {
public:
    VIArray();
    ~VIArray();
    int Init(int n);
    int Init(const VIArray &other);
    int Clear();
    int Allocate();
    int DestroyPool();
    int Begin() const { return size ? 0 : End(); }
    int End() const { return 0x7FFFFFFF; }
    int Next(int i) const { return i == size - 1 ? End() : i + 1; }
#ifdef VIARRAY_SIZE
    int Size() const { return size; }
    T *Data() const { return data; }
#endif

    T &operator[](int i) const { return data[i]; }

    int size;        // 0x00
    T *data;         // 0x04
};

template <class T> VIArray<T>::VIArray()
{
    size = 0;
    data = 0;
}

template <class T> VIArray<T>::~VIArray()
{
    if (data) {
        DestroyPool();
        if (data)
            delete[] (char *)data;
    }
}

template <class T> int VIArray<T>::Init(int n)
{
    if (Clear() < 0)
        return -1;
    size = n;
    return Allocate() < 0 ? -1 : 0;
}

template <class T> int VIArray<T>::Init(const VIArray<T> &other)
{
    if (Clear() < 0)
        return -1;
    size = other.size;
    if (Allocate() < 0)
        return -1;
    for (int i = 0; i < other.size; i++)
        new (&data[i]) T(other.data[i]);
    return 0;
}

template <class T> int VIArray<T>::Clear()
{
    if (data) {
        if (DestroyPool() < 0)
            return -1;
        if (data)
            delete[] (char *)data;
    }
    size = 0;
    data = 0;
    return 0;
}

template <class T> int VIArray<T>::Allocate()
{
    if (size) {
        // Raw storage, then one placement new per element, as retail has even for char and int.
        data = (T *)new char[size * sizeof(T)];
        if (!data)
            return -1;
        for (int i = 0; i < size; i++)
            new (&data[i]) T;
    }
    return 0;
}

template <class T> int VIArray<T>::DestroyPool()
{
    // The index advances before the element is destroyed, as in retail.
    for (int i = Begin(); i != End();) {
        int j = i;
        i = Next(i);
        data[j].~T();
    }
    return 0;
}

template <class T> class VIVector {
public:
    VIVector();
    ~VIVector();
    int Init(int n);
    int Init(const VIVector &other);
    int Clear();
    int Allocate();
    int Add(const T &value);
    int Add(); // default-constructed element
    int DestroyPool();
    int Begin() const { return size ? 0 : End(); }
    int End() const { return 0x7FFFFFFF; }
    int Next(int i) const { return i == size - 1 ? End() : i + 1; }
    int Size() const { return size; }

    T &operator[](int i) const { return data[i]; }

    int size;        // 0x00
    int capacity;    // 0x04
    T *data;         // 0x08
};

template <class T> VIVector<T>::VIVector()
{
    size = 0;
    capacity = 0;
    data = 0;
}

template <class T> VIVector<T>::~VIVector()
{
    if (data) {
        DestroyPool();
        if (data)
            delete[] (char *)data;
    }
}

template <class T> int VIVector<T>::Init(int n)
{
    if (Clear() < 0)
        return -1;
    capacity = n;
    return Allocate() < 0 ? -1 : 0;
}

template <class T> int VIVector<T>::Init(const VIVector<T> &other)
{
    if (Clear() < 0)
        return -1;
    capacity = other.capacity;
    if (Allocate() < 0)
        return -1;
    for (int i = 0; i < other.size; i++)
        new (&data[i]) T(other.data[i]);
    size = other.size;
    return 0;
}

template <class T> int VIVector<T>::Clear()
{
    if (data) {
        if (DestroyPool() < 0)
            return -1;
        if (data)
            delete[] (char *)data;
    }
    size = 0;
    capacity = 0;
    data = 0;
    return 0;
}

template <class T> int VIVector<T>::Allocate()
{
    if (capacity) {
        if (!data) {
            data = (T *)new char[capacity * sizeof(T)];
            if (!data)
                return -1;
        } else {
            T *grown = (T *)new char[capacity * sizeof(T)];
            if (!grown)
                return -1;
            for (int i = 0; i < size; i++)
                new (&grown[i]) T(data[i]);
            if (DestroyPool() < 0)
                return -1;
            if (data)
                delete[] (char *)data;
            data = grown;
        }
    }
    return 0;
}

template <class T> int VIVector<T>::Add(const T &value)
{
    if (size == capacity) {
        if (!size)
            capacity = 1;
        else
            capacity = size * 2;
        if (Allocate() < 0)
            return -1;
    }
    new (&data[size]) T(value);
    return size++;
}

template <class T> int VIVector<T>::Add()
{
    if (size == capacity) {
        if (!size)
            capacity = 1;
        else
            capacity = size * 2;
        if (Allocate() < 0)
            return -1;
    }
    new (&data[size]) T;
    return size++;
}

template <class T> int VIVector<T>::DestroyPool()
{
    // The index advances before the element is destroyed, as in VIArray.
    for (int i = Begin(); i != End();) {
        int j = i;
        i = Next(i);
        data[j].~T();
    }
    return 0;
}

#endif
