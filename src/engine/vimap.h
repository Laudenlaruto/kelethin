#ifndef FAYDARK_VIMAP_H
#define FAYDARK_VIMAP_H

#include "vicontainers.h" // placement new

// Retail inlined the iterators into their callers in some units.
#ifdef VIMAP_INLINE_ITERATORS
#define VIMAP_ITERATOR_INLINE inline
#else
#define VIMAP_ITERATOR_INLINE
#endif
#ifdef VIMAP_INLINE_END
#define VIMAP_END_INLINE inline
#else
#define VIMAP_END_INLINE VIMAP_ITERATOR_INLINE
#endif

// Red-black tree in a growable node pool. Index 0 is the black nil node.
template <class K, class V> class VIMap {
public:
    VIMap();
    ~VIMap();
    int Init(int n);
    int Clear();
    int Allocate();
    int LinkFreeChain(int first);
    int AddNode(int parent, int goLeft);
    int Insert(const K &key, const V &value);
    int Find(const K &key) const;
    int LeftRotate(int x);
    int RightRotate(int x);
    int Begin() const;
    int End() const;
    int Next(int i) const;
    int DestroyPool();
    int Erase(int i);
    int EraseFixup(int x);
    int FreeNode(int i);
    int Size() const;
    const K &Key(int i) const;
    V &operator[](int i) const { return nodes[i].value; }

    struct Node {
        int color;  // 0x00, 1 = red
        // Retail reloads `nodes` after stores to parent and left only (as for VIPool::Slot): the two members that mean
        // something else in a free node. (Accepted by the project's owner, 2026-12-28.)
        union { int parent; int nextFree; };
        union { int left; int freeMark; };
        int right;  // 0x0C
        K key;      // 0x10
        V value;
    };

    int count;    // 0x00
    int capacity; // 0x04
    Node *nodes;  // 0x08
    int root;     // 0x0C
    int freeHead; // 0x10
};

template <class K, class V> VIMap<K, V>::VIMap()
{
    capacity = 0;
    freeHead = -1;
    nodes = 0;
    root = 0;
    count = 0;
}

template <class K, class V> VIMap<K, V>::~VIMap()
{
    if (nodes) {
        DestroyPool();
        if (nodes)
            delete[] (char *)nodes;
    }
}

template <class K, class V> int VIMap<K, V>::Init(int n)
{
    if (Clear() < 0)
        return -1;
    capacity = n + 1;
    return Allocate() < 0 ? -1 : 0;
}

template <class K, class V> int VIMap<K, V>::Clear()
{
    if (nodes) {
        if (DestroyPool() < 0)
            return -1;
        if (nodes)
            delete[] (char *)nodes;
    }
    capacity = 0;
    nodes = 0;
    root = 0;
    freeHead = -1;
    count = 0;
    return 0;
}

template <class K, class V> int VIMap<K, V>::Allocate()
{
    if (capacity) {
        if (!nodes) {
            nodes = (Node *)new char[capacity * sizeof(Node)];
            if (!nodes)
                return -1;
            count++;
        } else {
            Node *grown = (Node *)new char[capacity * sizeof(Node)];
            if (!grown)
                return -1;
            for (int i = 1; i < count; i++)
                new (&grown[i]) Node(nodes[i]);
            if (DestroyPool() < 0)
                return -1;
            if (nodes)
                delete[] (char *)nodes;
            nodes = grown;
        }
        nodes[0].color = 0;
        nodes[0].left = 0;
        nodes[0].right = 0;
        nodes[0].parent = 0;
        if (LinkFreeChain(count > 0 ? count : 1) < 0)
            return -1;
    }
    return 0;
}

template <class K, class V> int VIMap<K, V>::LinkFreeChain(int first)
{
    freeHead = first;
    if (first >= capacity) {
        freeHead = -1;
    } else {
        int i;
        for (i = first; i < capacity - 1; i++) {
            nodes[i].nextFree = i + 1;
            nodes[i].freeMark = -2;
        }
        nodes[i].nextFree = -1;
        nodes[i].freeMark = -2;
    }
    return 0;
}

template <class K, class V> int VIMap<K, V>::AddNode(int parent, int goLeft)
{
    if (freeHead == -1) {
        if (!capacity)
            capacity = 2;
        else
            capacity *= 2;
        if (Allocate() < 0)
            return -1;
    }
    int n = freeHead;
    freeHead = nodes[n].nextFree;
    nodes[n].color = 1;
    nodes[n].left = 0;
    nodes[n].right = 0;
    nodes[n].parent = parent;
    if (parent) {
        if (goLeft)
            nodes[parent].left = n;
        else
            nodes[parent].right = n;
    } else {
        root = n;
    }
    count++;
    return n;
}


template <class K, class V> int VIMap<K, V>::Insert(const K &key, const V &value)
{
    int parent = 0;
    int goLeft = 0;
    int i = root;
    while (i) {
        parent = i;
        if (key < nodes[parent].key) {
            goLeft = 1;
            i = nodes[parent].left;
        } else if (nodes[parent].key < key) {
            goLeft = 0;
            i = nodes[parent].right;
        } else {
            return parent;
        }
    }
    int x = AddNode(parent, goLeft);
    if (x < 0)
        return -1;
    int n = x;
    new (&nodes[n].key) K(key);
    new (&nodes[n].value) V(value);
    while (x != root && nodes[nodes[x].parent].color) {
        parent = nodes[x].parent;
        if (parent == nodes[nodes[parent].parent].left) {
            i = nodes[nodes[parent].parent].right;
            if (nodes[i].color) {
                nodes[parent].color = 0;
                nodes[i].color = 0;
                nodes[nodes[parent].parent].color = 1;
                x = nodes[parent].parent;
            } else {
                if (x == nodes[parent].right) {
                    x = parent;
                    LeftRotate(x);
                }
                parent = nodes[x].parent;
                nodes[parent].color = 0;
                nodes[nodes[parent].parent].color = 1;
                RightRotate(nodes[parent].parent);
            }
        } else {
            i = nodes[nodes[parent].parent].left;
            if (nodes[i].color) {
                nodes[parent].color = 0;
                nodes[i].color = 0;
                nodes[nodes[parent].parent].color = 1;
                x = nodes[parent].parent;
            } else {
                if (x == nodes[parent].left) {
                    x = parent;
                    RightRotate(x);
                }
                parent = nodes[x].parent;
                nodes[parent].color = 0;
                nodes[nodes[parent].parent].color = 1;
                LeftRotate(nodes[parent].parent);
            }
        }
    }
    nodes[root].color = 0;
    return n;
}

template <class K, class V> int VIMap<K, V>::Find(const K &key) const
{
    for (int i = root; i;) {
        if (key < nodes[i].key)
            i = nodes[i].left;
        else if (nodes[i].key < key)
            i = nodes[i].right;
        else
            return i;
    }
    return End();
}

template <class K, class V> int VIMap<K, V>::FreeNode(int i)
{
    nodes[i].nextFree = freeHead;
    nodes[i].freeMark = -2;
    freeHead = i;
    count--;
    return 0;
}

template <class K, class V> int VIMap<K, V>::Erase(int i)
{
    int next = Next(i);
    int y;
    if (!nodes[i].left || !nodes[i].right)
        y = i;
    else
        y = next;
    int x;
    if (nodes[y].left)
        x = nodes[y].left;
    else
        x = nodes[y].right;
    nodes[x].parent = nodes[y].parent;
    if (!nodes[y].parent)
        root = x;
    else if (y == nodes[nodes[y].parent].left)
        nodes[nodes[y].parent].left = x;
    else
        nodes[nodes[y].parent].right = x;
    if (!nodes[y].color)
        EraseFixup(x);
    if (y != i) {
        nodes[y].parent = nodes[i].parent;
        nodes[y].left = nodes[i].left;
        nodes[y].right = nodes[i].right;
        nodes[y].color = nodes[i].color;
        if (!nodes[i].parent)
            root = y;
        else if (nodes[nodes[i].parent].left == i)
            nodes[nodes[i].parent].left = y;
        else
            nodes[nodes[i].parent].right = y;
        nodes[nodes[i].left].parent = y;
        nodes[nodes[i].right].parent = y;
    }
    FreeNode(i);
    return next;
}


template <class K, class V> int VIMap<K, V>::EraseFixup(int x)
{
    while (x != root && !nodes[x].color) {
        if (x == nodes[nodes[x].parent].left) {
            int w = nodes[nodes[x].parent].right;
            if (nodes[w].color) {
                nodes[w].color = 0;
                nodes[nodes[x].parent].color = 1;
                LeftRotate(nodes[x].parent);
                w = nodes[nodes[x].parent].right;
            }
            if (!nodes[nodes[w].left].color && !nodes[nodes[w].right].color) {
                nodes[w].color = 1;
                x = nodes[x].parent;
            } else {
                if (!nodes[nodes[w].right].color) {
                    nodes[nodes[w].left].color = 0;
                    nodes[w].color = 1;
                    RightRotate(w);
                    w = nodes[nodes[x].parent].right;
                }
                nodes[w].color = nodes[nodes[x].parent].color;
                nodes[nodes[x].parent].color = 0;
                nodes[nodes[w].right].color = 0;
                LeftRotate(nodes[x].parent);
                x = root;
            }
        } else {
            int w = nodes[nodes[x].parent].left;
            if (nodes[w].color) {
                nodes[w].color = 0;
                nodes[nodes[x].parent].color = 1;
                RightRotate(nodes[x].parent);
                w = nodes[nodes[x].parent].left;
            }
            if (!nodes[nodes[w].right].color && !nodes[nodes[w].left].color) {
                nodes[w].color = 1;
                x = nodes[x].parent;
            } else {
                if (!nodes[nodes[w].left].color) {
                    nodes[nodes[w].right].color = 0;
                    nodes[w].color = 1;
                    LeftRotate(w);
                    w = nodes[nodes[x].parent].left;
                }
                nodes[w].color = nodes[nodes[x].parent].color;
                nodes[nodes[x].parent].color = 0;
                nodes[nodes[w].left].color = 0;
                RightRotate(nodes[x].parent);
                x = root;
            }
        }
    }
    nodes[x].color = 0;
    return 0;
}

template <class K, class V> int VIMap<K, V>::LeftRotate(int x)
{
    int y = nodes[x].right;
    nodes[x].right = nodes[y].left;
    if (nodes[y].left)
        nodes[nodes[y].left].parent = x;
    nodes[y].parent = nodes[x].parent;
    if (!nodes[x].parent)
        root = y;
    else if (x == nodes[nodes[x].parent].left)
        nodes[nodes[x].parent].left = y;
    else
        nodes[nodes[x].parent].right = y;
    nodes[y].left = x;
    nodes[x].parent = y;
    return 0;
}

template <class K, class V> int VIMap<K, V>::RightRotate(int x)
{
    int y = nodes[x].left;
    nodes[x].left = nodes[y].right;
    if (nodes[y].right)
        nodes[nodes[y].right].parent = x;
    nodes[y].parent = nodes[x].parent;
    if (!nodes[x].parent)
        root = y;
    else if (x == nodes[nodes[x].parent].left)
        nodes[nodes[x].parent].left = y;
    else
        nodes[nodes[x].parent].right = y;
    nodes[y].right = x;
    nodes[x].parent = y;
    return 0;
}

template <class K, class V> int VIMap<K, V>::Begin() const
{
    int i = root;
    if (i)
        while (nodes[i].left)
            i = nodes[i].left;
    return i;
}

template <class K, class V> VIMAP_END_INLINE int VIMap<K, V>::End() const
{
    return 0;
}

template <class K, class V> VIMAP_ITERATOR_INLINE int VIMap<K, V>::Next(int i) const
{
    if (nodes[i].right != 0) {
        i = nodes[i].right;
        while (nodes[i].left != 0)
            i = nodes[i].left;
    } else {
        int p = nodes[i].parent;
        while (p != 0 && nodes[p].right == i) {
            i = p;
            p = nodes[p].parent;
        }
        i = p;
    }
    return i;
}

template <class K, class V> int VIMap<K, V>::Size() const
{
    int n = count - 1;
    return n < 0 ? 0 : n;
}

template <class K, class V> const K &VIMap<K, V>::Key(int i) const
{
    return nodes[i].key;
}

template <class K, class V> int VIMap<K, V>::DestroyPool()
{
    for (int i = Begin(); i != End(); i = Next(i))
        ;
    return 0;
}

// VIMultiMap (duplicate keys) and VISet (keys only) share the tree. Only the members that match
// are defined here; the rest are declared where a definition calls them.
template <class K, class V> class VIMultiMap {
public:
    VIMultiMap();
    ~VIMultiMap();
    int Init(int n);
    int Clear();
    int Allocate();
    int Find(const K &key) const;
    int Begin() const;
    int End() const;
    int Next(int i) const;
    int DestroyPool();
    int Last() const;
    int Prev(int i) const;
    int LowerBound(const K &key) const;
    const K &Key(int i) const;
    V &operator[](int i) const { return nodes[i].value; }
    int Size() const;
    int LinkFreeChain(int first);
    int AddNode(int parent, int goLeft);
    int Insert(const K &key, const V &value);
    int LeftRotate(int x);
    int RightRotate(int x);
    int Erase(int i);
    int EraseFixup(int x);
    int FreeNode(int i);

    struct Node {
        int color;
        union { int parent; int nextFree; }; // as in VIMap
        union { int left; int freeMark; };
        int right;
        K key;
        V value;
    };

    int count;    // 0x00
    int capacity; // 0x04
    Node *nodes;  // 0x08
    int root;     // 0x0C
    int freeHead; // 0x10
};

template <class K, class V> VIMultiMap<K, V>::VIMultiMap()
{
    capacity = 0;
    freeHead = -1;
    nodes = 0;
    root = 0;
    count = 0;
}

template <class K, class V> VIMultiMap<K, V>::~VIMultiMap()
{
    if (nodes) {
        DestroyPool();
        if (nodes)
            delete[] (char *)nodes;
    }
}

template <class K, class V> int VIMultiMap<K, V>::Init(int n)
{
    if (Clear() < 0)
        return -1;
    capacity = n + 1;
    return Allocate() < 0 ? -1 : 0;
}

template <class K, class V> int VIMultiMap<K, V>::Clear()
{
    if (nodes) {
        if (DestroyPool() < 0)
            return -1;
        if (nodes)
            delete[] (char *)nodes;
    }
    capacity = 0;
    nodes = 0;
    root = 0;
    freeHead = -1;
    count = 0;
    return 0;
}

template <class K, class V> int VIMultiMap<K, V>::Find(const K &key) const
{
    for (int i = root; i;) {
        if (key < nodes[i].key)
            i = nodes[i].left;
        else if (nodes[i].key < key)
            i = nodes[i].right;
        else
            return i;
    }
    return End();
}

template <class K, class V> int VIMultiMap<K, V>::Begin() const
{
    int i = root;
    if (i)
        while (nodes[i].left)
            i = nodes[i].left;
    return i;
}

template <class K, class V> VIMAP_END_INLINE int VIMultiMap<K, V>::End() const
{
    return 0;
}

template <class K, class V> VIMAP_ITERATOR_INLINE int VIMultiMap<K, V>::Next(int i) const
{
    if (nodes[i].right != 0) {
        i = nodes[i].right;
        while (nodes[i].left != 0)
            i = nodes[i].left;
    } else {
        int p = nodes[i].parent;
        while (p != 0 && nodes[p].right == i) {
            i = p;
            p = nodes[p].parent;
        }
        i = p;
    }
    return i;
}

template <class K, class V> int VIMultiMap<K, V>::Last() const
{
    int i = root;
    if (i)
        while (nodes[i].right)
            i = nodes[i].right;
    return i;
}

template <class K, class V> int VIMultiMap<K, V>::Prev(int i) const
{
    if (i == End())
        return Last();
    if (nodes[i].left) {
        for (i = nodes[i].left; nodes[i].right; i = nodes[i].right)
            ;
    } else {
        int p;
        while ((p = nodes[i].parent) != 0 && nodes[p].left == i)
            i = p;
        i = p;
    }
    return i;
}

// The first entry whose key is not less than key.
template <class K, class V> int VIMultiMap<K, V>::LowerBound(const K &key) const
{
    int last = 0;
    for (int i = root; i;) {
        last = i;
        if (key < nodes[i].key)
            i = nodes[i].left;
        else if (nodes[i].key < key)
            i = nodes[i].right;
        else
            i = nodes[i].left;
    }
    if (last && nodes[last].key < key)
        return Next(last);
    return last;
}

template <class K, class V> int VIMultiMap<K, V>::Size() const
{
    int n = count - 1;
    return n < 0 ? 0 : n;
}

template <class K, class V> const K &VIMultiMap<K, V>::Key(int i) const
{
    return nodes[i].key;
}

template <class K, class V> int VIMultiMap<K, V>::DestroyPool()
{
    // The index advances before the value is destroyed, as in VIPool.
    for (int i = Begin(); i != End();) {
        int j = i;
        i = Next(i);
        nodes[j].value.~V();
    }
    return 0;
}

// The same tree code as in VIMap; equal keys go to the right.
template <class K, class V> int VIMultiMap<K, V>::Allocate()
{
    if (capacity) {
        if (!nodes) {
            nodes = (Node *)new char[capacity * sizeof(Node)];
            if (!nodes)
                return -1;
            count++;
        } else {
            Node *grown = (Node *)new char[capacity * sizeof(Node)];
            if (!grown)
                return -1;
            for (int i = 0; i < count; i++)
                new (&grown[i]) Node(nodes[i]);
            if (DestroyPool() < 0)
                return -1;
            if (nodes)
                delete[] (char *)nodes;
            nodes = grown;
        }
        nodes[0].color = 0;
        nodes[0].left = 0;
        nodes[0].right = 0;
        nodes[0].parent = 0;
        if (LinkFreeChain(count > 0 ? count : 1) < 0)
            return -1;
    }
    return 0;
}

template <class K, class V> int VIMultiMap<K, V>::LinkFreeChain(int first)
{
    freeHead = first;
    if (first >= capacity) {
        freeHead = -1;
    } else {
        int i;
        for (i = first; i < capacity - 1; i++) {
            nodes[i].nextFree = i + 1;
            nodes[i].freeMark = -2;
        }
        nodes[i].nextFree = -1;
        nodes[i].freeMark = -2;
    }
    return 0;
}

template <class K, class V> int VIMultiMap<K, V>::AddNode(int parent, int goLeft)
{
    if (freeHead == -1) {
        if (!capacity)
            capacity = 2;
        else
            capacity *= 2;
        if (Allocate() < 0)
            return -1;
    }
    int n = freeHead;
    freeHead = nodes[n].nextFree;
    nodes[n].color = 1;
    nodes[n].left = 0;
    nodes[n].right = 0;
    nodes[n].parent = parent;
    if (parent) {
        if (goLeft)
            nodes[parent].left = n;
        else
            nodes[parent].right = n;
    } else {
        root = n;
    }
    count++;
    return n;
}


template <class K, class V> int VIMultiMap<K, V>::Insert(const K &key, const V &value)
{
    int parent = 0;
    int goLeft = 0;
    int i = root;
    while (i) {
        parent = i;
        if (key < nodes[i].key) {
            goLeft = 1;
            i = nodes[i].left;
        } else if (nodes[i].key < key) {
            goLeft = 0;
            i = nodes[i].right;
        } else {                // an equal key goes to the right too: retail makes the comparison (sltu a0,v1,a3) and does not use it
            goLeft = 0;
            i = nodes[i].right;
        }
    }
    int x = AddNode(parent, goLeft);
    if (x < 0)
        return -1;
    int n = x;
    new (&nodes[n].key) K(key);
    new (&nodes[n].value) V(value);
    while (x != root && nodes[nodes[x].parent].color) {
        parent = nodes[x].parent;
        if (parent == nodes[nodes[parent].parent].left) {
            i = nodes[nodes[parent].parent].right;
            if (nodes[i].color) {
                nodes[parent].color = 0;
                nodes[i].color = 0;
                nodes[nodes[parent].parent].color = 1;
                x = nodes[parent].parent;
            } else {
                if (x == nodes[parent].right) {
                    x = parent;
                    LeftRotate(x);
                }
                parent = nodes[x].parent;
                nodes[parent].color = 0;
                nodes[nodes[parent].parent].color = 1;
                RightRotate(nodes[parent].parent);
            }
        } else {
            i = nodes[nodes[parent].parent].left;
            if (nodes[i].color) {
                nodes[parent].color = 0;
                nodes[i].color = 0;
                nodes[nodes[parent].parent].color = 1;
                x = nodes[parent].parent;
            } else {
                if (x == nodes[parent].left) {
                    x = parent;
                    RightRotate(x);
                }
                parent = nodes[x].parent;
                nodes[parent].color = 0;
                nodes[nodes[parent].parent].color = 1;
                LeftRotate(nodes[parent].parent);
            }
        }
    }
    nodes[root].color = 0;
    return n;
}

template <class K, class V> int VIMultiMap<K, V>::FreeNode(int i)
{
    nodes[i].value.~V();
    nodes[i].nextFree = freeHead;
    nodes[i].freeMark = -2;
    freeHead = i;
    count--;
    return 0;
}

template <class K, class V> int VIMultiMap<K, V>::Erase(int i)
{
    int next = Next(i);
    int y;
    if (!nodes[i].left || !nodes[i].right)
        y = i;
    else
        y = next;
    int x;
    if (nodes[y].left)
        x = nodes[y].left;
    else
        x = nodes[y].right;
    nodes[x].parent = nodes[y].parent;
    if (!nodes[y].parent)
        root = x;
    else if (y == nodes[nodes[y].parent].left)
        nodes[nodes[y].parent].left = x;
    else
        nodes[nodes[y].parent].right = x;
    if (!nodes[y].color)
        EraseFixup(x);
    if (y != i) {
        nodes[y].parent = nodes[i].parent;
        nodes[y].left = nodes[i].left;
        nodes[y].right = nodes[i].right;
        nodes[y].color = nodes[i].color;
        if (!nodes[i].parent)
            root = y;
        else if (nodes[nodes[i].parent].left == i)
            nodes[nodes[i].parent].left = y;
        else
            nodes[nodes[i].parent].right = y;
        nodes[nodes[i].left].parent = y;
        nodes[nodes[i].right].parent = y;
    }
    FreeNode(i);
    return next;
}


template <class K, class V> int VIMultiMap<K, V>::EraseFixup(int x)
{
    while (x != root && !nodes[x].color) {
        if (x == nodes[nodes[x].parent].left) {
            int w = nodes[nodes[x].parent].right;
            if (nodes[w].color) {
                nodes[w].color = 0;
                nodes[nodes[x].parent].color = 1;
                LeftRotate(nodes[x].parent);
                w = nodes[nodes[x].parent].right;
            }
            if (!nodes[nodes[w].left].color && !nodes[nodes[w].right].color) {
                nodes[w].color = 1;
                x = nodes[x].parent;
            } else {
                if (!nodes[nodes[w].right].color) {
                    nodes[nodes[w].left].color = 0;
                    nodes[w].color = 1;
                    RightRotate(w);
                    w = nodes[nodes[x].parent].right;
                }
                nodes[w].color = nodes[nodes[x].parent].color;
                nodes[nodes[x].parent].color = 0;
                nodes[nodes[w].right].color = 0;
                LeftRotate(nodes[x].parent);
                x = root;
            }
        } else {
            int w = nodes[nodes[x].parent].left;
            if (nodes[w].color) {
                nodes[w].color = 0;
                nodes[nodes[x].parent].color = 1;
                RightRotate(nodes[x].parent);
                w = nodes[nodes[x].parent].left;
            }
            if (!nodes[nodes[w].right].color && !nodes[nodes[w].left].color) {
                nodes[w].color = 1;
                x = nodes[x].parent;
            } else {
                if (!nodes[nodes[w].left].color) {
                    nodes[nodes[w].right].color = 0;
                    nodes[w].color = 1;
                    LeftRotate(w);
                    w = nodes[nodes[x].parent].left;
                }
                nodes[w].color = nodes[nodes[x].parent].color;
                nodes[nodes[x].parent].color = 0;
                nodes[nodes[w].left].color = 0;
                RightRotate(nodes[x].parent);
                x = root;
            }
        }
    }
    nodes[x].color = 0;
    return 0;
}

template <class K, class V> int VIMultiMap<K, V>::LeftRotate(int x)
{
    int y = nodes[x].right;
    nodes[x].right = nodes[y].left;
    if (nodes[y].left)
        nodes[nodes[y].left].parent = x;
    nodes[y].parent = nodes[x].parent;
    if (!nodes[x].parent)
        root = y;
    else if (x == nodes[nodes[x].parent].left)
        nodes[nodes[x].parent].left = y;
    else
        nodes[nodes[x].parent].right = y;
    nodes[y].left = x;
    nodes[x].parent = y;
    return 0;
}

template <class K, class V> int VIMultiMap<K, V>::RightRotate(int x)
{
    int y = nodes[x].left;
    nodes[x].left = nodes[y].right;
    if (nodes[y].right)
        nodes[nodes[y].right].parent = x;
    nodes[y].parent = nodes[x].parent;
    if (!nodes[x].parent)
        root = y;
    else if (x == nodes[nodes[x].parent].left)
        nodes[nodes[x].parent].left = y;
    else
        nodes[nodes[x].parent].right = y;
    nodes[y].right = x;
    nodes[x].parent = y;
    return 0;
}

template <class K> class VISet {
public:
    VISet();
    ~VISet();
    int Init(int n);
    int Clear();
    int Allocate();
    int Find(const K &key) const;
    int Begin() const;
    int End() const;
    int Next(int i) const;
    int DestroyPool();
    int LinkFreeChain(int first);
    int AddNode(int parent, int goLeft);
    int Insert(const K &key);
    int LeftRotate(int x);
    int RightRotate(int x);
    int Erase(int i);
    int EraseFixup(int x);
    int FreeNode(int i);
    K &operator[](int i) const { return nodes[i].key; }

    struct Node {
        int color;
        union { int parent; int nextFree; }; // as in VIMap
        union { int left; int freeMark; };
        int right;
        K key;
    };

    int count;    // 0x00
    int capacity; // 0x04
    Node *nodes;  // 0x08
    int root;     // 0x0C
    int freeHead; // 0x10
};

template <class K> VISet<K>::VISet()
{
    capacity = 0;
    freeHead = -1;
    nodes = 0;
    root = 0;
    count = 0;
}

template <class K> VISet<K>::~VISet()
{
    if (nodes) {
        DestroyPool();
        if (nodes)
            delete[] (char *)nodes;
    }
}

template <class K> int VISet<K>::Init(int n)
{
    if (Clear() < 0)
        return -1;
    capacity = n + 1;
    return Allocate() < 0 ? -1 : 0;
}

template <class K> int VISet<K>::Clear()
{
    if (nodes) {
        if (DestroyPool() < 0)
            return -1;
        if (nodes)
            delete[] (char *)nodes;
    }
    capacity = 0;
    nodes = 0;
    root = 0;
    freeHead = -1;
    count = 0;
    return 0;
}

template <class K> int VISet<K>::Find(const K &key) const
{
    for (int i = root; i;) {
        if (key < nodes[i].key)
            i = nodes[i].left;
        else if (nodes[i].key < key)
            i = nodes[i].right;
        else
            return i;
    }
    return End();
}

template <class K> int VISet<K>::Begin() const
{
    int i = root;
    if (i)
        while (nodes[i].left)
            i = nodes[i].left;
    return i;
}

template <class K> int VISet<K>::End() const
{
    return 0;
}

template <class K> int VISet<K>::Next(int i) const
{
    if (nodes[i].right != 0) {
        i = nodes[i].right;
        while (nodes[i].left != 0)
            i = nodes[i].left;
    } else {
        int p = nodes[i].parent;
        while (p != 0 && nodes[p].right == i) {
            i = p;
            p = nodes[p].parent;
        }
        i = p;
    }
    return i;
}

template <class K> int VISet<K>::DestroyPool()
{
    for (int i = Begin(); i != End(); i = Next(i))
        ;
    return 0;
}

// The same tree code as in VIMap, without values.
template <class K> int VISet<K>::Allocate()
{
    if (capacity) {
        if (!nodes) {
            nodes = (Node *)new char[capacity * sizeof(Node)];
            if (!nodes)
                return -1;
            count++;
        } else {
            Node *grown = (Node *)new char[capacity * sizeof(Node)];
            if (!grown)
                return -1;
            for (int i = 1; i < count; i++)
                new (&grown[i]) Node(nodes[i]);
            if (DestroyPool() < 0)
                return -1;
            if (nodes)
                delete[] (char *)nodes;
            nodes = grown;
        }
        nodes[0].color = 0;
        nodes[0].left = 0;
        nodes[0].right = 0;
        nodes[0].parent = 0;
        if (LinkFreeChain(count > 0 ? count : 1) < 0)
            return -1;
    }
    return 0;
}

template <class K> int VISet<K>::LinkFreeChain(int first)
{
    freeHead = first;
    if (first >= capacity) {
        freeHead = -1;
    } else {
        int i;
        for (i = first; i < capacity - 1; i++) {
            nodes[i].nextFree = i + 1;
            nodes[i].freeMark = -2;
        }
        nodes[i].nextFree = -1;
        nodes[i].freeMark = -2;
    }
    return 0;
}

template <class K> int VISet<K>::AddNode(int parent, int goLeft)
{
    if (freeHead == -1) {
        if (!capacity)
            capacity = 2;
        else
            capacity *= 2;
        if (Allocate() < 0)
            return -1;
    }
    int n = freeHead;
    freeHead = nodes[n].nextFree;
    nodes[n].color = 1;
    nodes[n].left = 0;
    nodes[n].right = 0;
    nodes[n].parent = parent;
    if (parent) {
        if (goLeft)
            nodes[parent].left = n;
        else
            nodes[parent].right = n;
    } else {
        root = n;
    }
    count++;
    return n;
}


template <class K> int VISet<K>::Insert(const K &key)
{
    int parent = 0;
    int goLeft = 0;
    int i = root;
    while (i) {
        parent = i;
        if (key < nodes[parent].key) {
            goLeft = 1;
            i = nodes[parent].left;
        } else if (nodes[parent].key < key) {
            goLeft = 0;
            i = nodes[parent].right;
        } else {
            return parent;
        }
    }
    int x = AddNode(parent, goLeft);
    if (x < 0)
        return -1;
    int n = x;
    new (&nodes[n].key) K(key);
    while (x != root && nodes[nodes[x].parent].color) {
        parent = nodes[x].parent;
        if (parent == nodes[nodes[parent].parent].left) {
            i = nodes[nodes[parent].parent].right;
            if (nodes[i].color) {
                nodes[parent].color = 0;
                nodes[i].color = 0;
                nodes[nodes[parent].parent].color = 1;
                x = nodes[parent].parent;
            } else {
                if (x == nodes[parent].right) {
                    x = parent;
                    LeftRotate(x);
                }
                parent = nodes[x].parent;
                nodes[parent].color = 0;
                nodes[nodes[parent].parent].color = 1;
                RightRotate(nodes[parent].parent);
            }
        } else {
            i = nodes[nodes[parent].parent].left;
            if (nodes[i].color) {
                nodes[parent].color = 0;
                nodes[i].color = 0;
                nodes[nodes[parent].parent].color = 1;
                x = nodes[parent].parent;
            } else {
                if (x == nodes[parent].left) {
                    x = parent;
                    RightRotate(x);
                }
                parent = nodes[x].parent;
                nodes[parent].color = 0;
                nodes[nodes[parent].parent].color = 1;
                LeftRotate(nodes[parent].parent);
            }
        }
    }
    nodes[root].color = 0;
    return n;
}

template <class K> int VISet<K>::FreeNode(int i)
{
    nodes[i].nextFree = freeHead;
    nodes[i].freeMark = -2;
    freeHead = i;
    count--;
    return 0;
}

template <class K> int VISet<K>::Erase(int i)
{
    int next = Next(i);
    int y;
    if (!nodes[i].left || !nodes[i].right)
        y = i;
    else
        y = next;
    int x;
    if (nodes[y].left)
        x = nodes[y].left;
    else
        x = nodes[y].right;
    nodes[x].parent = nodes[y].parent;
    if (!nodes[y].parent)
        root = x;
    else if (y == nodes[nodes[y].parent].left)
        nodes[nodes[y].parent].left = x;
    else
        nodes[nodes[y].parent].right = x;
    if (!nodes[y].color)
        EraseFixup(x);
    if (y != i) {
        nodes[y].parent = nodes[i].parent;
        nodes[y].left = nodes[i].left;
        nodes[y].right = nodes[i].right;
        nodes[y].color = nodes[i].color;
        if (!nodes[i].parent)
            root = y;
        else if (nodes[nodes[i].parent].left == i)
            nodes[nodes[i].parent].left = y;
        else
            nodes[nodes[i].parent].right = y;
        nodes[nodes[i].left].parent = y;
        nodes[nodes[i].right].parent = y;
    }
    FreeNode(i);
    return next;
}


template <class K> int VISet<K>::EraseFixup(int x)
{
    while (x != root && !nodes[x].color) {
        if (x == nodes[nodes[x].parent].left) {
            int w = nodes[nodes[x].parent].right;
            if (nodes[w].color) {
                nodes[w].color = 0;
                nodes[nodes[x].parent].color = 1;
                LeftRotate(nodes[x].parent);
                w = nodes[nodes[x].parent].right;
            }
            if (!nodes[nodes[w].left].color && !nodes[nodes[w].right].color) {
                nodes[w].color = 1;
                x = nodes[x].parent;
            } else {
                if (!nodes[nodes[w].right].color) {
                    nodes[nodes[w].left].color = 0;
                    nodes[w].color = 1;
                    RightRotate(w);
                    w = nodes[nodes[x].parent].right;
                }
                nodes[w].color = nodes[nodes[x].parent].color;
                nodes[nodes[x].parent].color = 0;
                nodes[nodes[w].right].color = 0;
                LeftRotate(nodes[x].parent);
                x = root;
            }
        } else {
            int w = nodes[nodes[x].parent].left;
            if (nodes[w].color) {
                nodes[w].color = 0;
                nodes[nodes[x].parent].color = 1;
                RightRotate(nodes[x].parent);
                w = nodes[nodes[x].parent].left;
            }
            if (!nodes[nodes[w].right].color && !nodes[nodes[w].left].color) {
                nodes[w].color = 1;
                x = nodes[x].parent;
            } else {
                if (!nodes[nodes[w].left].color) {
                    nodes[nodes[w].right].color = 0;
                    nodes[w].color = 1;
                    LeftRotate(w);
                    w = nodes[nodes[x].parent].left;
                }
                nodes[w].color = nodes[nodes[x].parent].color;
                nodes[nodes[x].parent].color = 0;
                nodes[nodes[w].left].color = 0;
                RightRotate(nodes[x].parent);
                x = root;
            }
        }
    }
    nodes[x].color = 0;
    return 0;
}

template <class K> int VISet<K>::LeftRotate(int x)
{
    int y = nodes[x].right;
    nodes[x].right = nodes[y].left;
    if (nodes[y].left)
        nodes[nodes[y].left].parent = x;
    nodes[y].parent = nodes[x].parent;
    if (!nodes[x].parent)
        root = y;
    else if (x == nodes[nodes[x].parent].left)
        nodes[nodes[x].parent].left = y;
    else
        nodes[nodes[x].parent].right = y;
    nodes[y].left = x;
    nodes[x].parent = y;
    return 0;
}

template <class K> int VISet<K>::RightRotate(int x)
{
    int y = nodes[x].left;
    nodes[x].left = nodes[y].right;
    if (nodes[y].right)
        nodes[nodes[y].right].parent = x;
    nodes[y].parent = nodes[x].parent;
    if (!nodes[x].parent)
        root = y;
    else if (x == nodes[nodes[x].parent].left)
        nodes[nodes[x].parent].left = y;
    else
        nodes[nodes[x].parent].right = y;
    nodes[y].right = x;
    nodes[x].parent = y;
    return 0;
}

#endif
