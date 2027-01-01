#ifndef ROUTE_H
#define ROUTE_H

#include "item.h"

// A way from one lattice node to another.
struct RouteWay {
    unsigned short bits;            // the node; the top bit is set on every way that is made

    int node() const { return bits & 0x7FFF; }
    void set(int n) { bits = n | 0x8000; }
};

// Route lattice node: 512 records of 64 bytes in nodes_00438F08.
struct RouteLatticeNode {
    Point3 pos;                     // 0x00
    RouteWay neighbours[12];        // 0x0C
    short links[8];                 // 0x24 per cluster: the nearest of its nodes that leads here (-1 = none)
    short count;                    // 0x34 of neighbours
    short heapIndex;                // 0x36 routePlot: place in the heap (-1 = not in it yet, -2 = done)
    short next;                     // 0x38 free list; routePlot: the node the way comes from
    short parent;                   // 0x3A cluster it belongs to (-1 = the lattice itself, -2 = free)
    int generation;                 // 0x3C routePlot: search that heapIndex and next belong to
};

// Cache entry of 8 recently used clusters (0x20 bytes each) in clustercache: the nodes made for a place that is no lattice node.
struct RouteCluster {
    int node;                       // 0x00
    int lastUsed;                   // 0x04
    Point3 pos;                     // 0x08
    float radius;                   // 0x14
    int state;                      // 0x18 what the request wanted (RouteQueue::f2C; -1 = a start, -2 = free)
    int f1C;                        // 0x1C
};

// One of the 16 lattice points nearest to a place. A node number of 512 or more stands for a point on the edge between two
// nodes: 512 + 512 * a + b.
struct RouteLink {
    int node;                       // 0x00 (-1 = empty)
    float dist;                     // 0x04
    Point3 pos;                     // 0x08
};

// An entry of the heap of the search.
struct RouteHeap {
    RouteLatticeNode *node;
    float cost;
    RouteHeap() {}
};

struct RouteBuffer {                // a corner of a route, as Creature::route has it
    int x, y;
};

extern RouteLatticeNode nodes_00438F08[512];
extern RouteCluster clustercache[8];
extern int nodecount;
extern int nodeused;
extern int freeroot;

struct _worldHeader;
extern _worldHeader *world;
float worldFindHeight(_worldHeader *w, Point3 at, float maxDelta);

void P_Line(Point3 from, Point3 to, unsigned char r0, unsigned char g0, unsigned char b0, unsigned char a0,
            unsigned char r1, unsigned char g1, unsigned char b1, unsigned char a1, float width);
void routeAddNode(Point3 p);
void routeDrawLattice();
void routeClear();

#endif
