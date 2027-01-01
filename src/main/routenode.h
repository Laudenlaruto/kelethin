// Inline functions of the route lattice (unit main/routeClear), used by routeAddNode and routePlot.
#ifndef ROUTENODE_H
#define ROUTENODE_H

#include "route.h"
#include "vec.h"

extern int drawFrameNm;

inline float routeDistanceSq(const Point3 &a, const Point3 &b)
{
    Point3 d = a - b;
    return dot(d, d);
}

inline float routeDistance(const Point3 &a, const Point3 &b)
{
    Point3 d(a.x - b.x, a.y - b.y, a.z - b.z);
    return sqrtf(dot(d, d));
}

// Frees node `n` and everything that was hanging off it.
inline void routeUnrollVnode(int n)
{
    int owner = nodes_00438F08[n].parent;
    if (owner == -2)
        return;
    int count = nodes_00438F08[n].count;
    nodes_00438F08[n].count = 0;
    nodes_00438F08[n].parent = -2;
    nodes_00438F08[n].next = freeroot;
    freeroot = n;
    nodeused--;
    for (int i = 0; i < count; i++) {
        int c = nodes_00438F08[n].neighbours[i].node();
        nodes_00438F08[c].links[owner] = -1;
        if (nodes_00438F08[c].parent == owner)
            routeUnrollVnode(c);
    }
}

// Frees the cluster that has not been used for the longest time.
inline void routeFreeOldestCluster()
{
    int best = -1;
    int oldest = -1;
    for (int i = 0; i < 8; i++) {
        if (clustercache[i].state == -2)
            continue;
        int age = drawFrameNm - clustercache[i].lastUsed;
        if (age > oldest) {
            oldest = age;
            best = i;
        }
    }
    routeUnrollVnode(clustercache[best].node);
    clustercache[best].state = -2;
}

inline int routeNewCluster()
{
    for (int i = 0; i < 8; i++)
        if (clustercache[i].state == -2)
            return i;
    routeFreeOldestCluster();
    for (int i = 0; i < 8; i++)
        if (clustercache[i].state == -2)
            return i;
#ifdef FAYDARK_PC
    return 0;                   // the original returns nothing here
#endif
}

// A node at `p` that belongs to a cluster.
inline int routeNewNode(const Point3 &p, int cluster)
{
    while (freeroot == -1)
        routeFreeOldestCluster();
    int n = freeroot;
    freeroot = nodes_00438F08[n].next;
    nodes_00438F08[n].pos = p;
    nodes_00438F08[n].count = 0;
    nodes_00438F08[n].parent = cluster;
    nodeused++;
    return n;
}

// Gives node `from` a way to node `to`.
inline void routeAddNeighbour(int from, int to)
{
    nodes_00438F08[from].neighbours[nodes_00438F08[from].count].set(to);
    nodes_00438F08[from].count++;
}

#endif
