// routePlot (unit main/routeClear): plans the oldest request of the route queue.
//
// The world has a lattice of waypoints (nodes_00438F08, the first nodecount of them are fixed). A place that somebody
// walks from or to is not a waypoint, so it gets nodes of its own that are tied into the lattice: a "cluster". The last 8
// clusters are kept (clustercache), each with a number that indexes RouteLatticeNode::links. routePlot finds or makes the
// clusters of both ends and searches the cheapest way between them with a binary heap (Dijkstra).
#include "creature.h"
#include "routenode.h"
#include "world.h"

#define ROUTE_FAR 1e20f

extern RouteLink routeLinks[16];
extern RouteHeap heap[512];
extern Point3 route_dirs[8];
extern int route_generation;
extern int heapcount;

extern "C" void qsort(void *base, __SIZE_TYPE__ n, __SIZE_TYPE__ size, int (*compare)(const void *, const void *));
template <class T> void swap(T &a, T &b);
int rlcompare(const void *a, const void *b);     // by RouteLink::dist (gameobject.cpp)

inline double fabs(double x) { return __builtin_fabs(x); }

// Puts a lattice point into routeLinks (sorted by distance) if it is nearer than the last one there.
inline void routeInsertLink(int node, float dist)
{
    if (dist > routeLinks[15].dist)
        return;
    for (int i = 0; i < 16; i++) {
        if (dist < routeLinks[i].dist) {
            swap(routeLinks[i].node, node);
            swap(routeLinks[i].dist, dist);
        }
    }
}

// Takes the points on the ways between two nodes into account as well (see RouteLink::node); switched off. Inferred from retail's
// stack frame, and listed in tools/fakematch_exceptions.txt.
static const int edgeLinks = 0;

// Fills routeLinks with the 16 lattice nodes nearest to `p`.
inline void routeFindLinks(const Point3 &p)
{
    for (int i = 0; i < 16; i++) {
        routeLinks[i].node = -1;
        routeLinks[i].dist = ROUTE_FAR;
    }
    for (int n = 0; n < nodecount; n++) {
        float dist = routeDistance(nodes_00438F08[n].pos, p);
        routeInsertLink(n, dist);
        for (int i = 0; i < nodes_00438F08[n].count; i++) {
            int to = nodes_00438F08[n].neighbours[i].node();
            if (edgeLinks) {
                Point3 way = nodes_00438F08[to].pos - nodes_00438F08[n].pos;
                Point3 off = p - nodes_00438F08[n].pos;
                float t = dot(off, way) / dot(way, way);
                if (t >= 0.0f && t <= 1.0f) {
                    Point3 at = nodes_00438F08[n].pos + way * t;
                    routeInsertLink(512 + n * 512 + to, routeDistance(at, p));
                }
            }
        }
    }
}

// Gives node `from` a way to node `to`; `to` remembers its nearest node of the cluster.
// The unused reads of a node here and in routePlot's search are inferred: retail needs the one in routePlot, and the European build
// (SLES_523.25, compiled with -G0) puts four spilled registers in other stack slots without the one here. Which field was read is not known.
inline void routeAddLink(int from, int to, float dist, int cluster)
{
    int parent = nodes_00438F08[to].parent;     // not used
    routeAddNeighbour(from, to);
#if defined(FAYDARK_PC) && !defined(__APPLE__)
    // No node yet (-1): the original reads in front of the table, where small numbers lie, which count as 0. Here it would be halves of addresses, other ones at every start.
    const int nearest = nodes_00438F08[to].links[cluster];
    if (dist < routeDistance(nearest == -1 ? Point3(0.0f, 0.0f, 0.0f) : nodes_00438F08[nearest].pos, nodes_00438F08[to].pos))
#else
    if (dist < routeDistance(nodes_00438F08[nodes_00438F08[to].links[cluster]].pos, nodes_00438F08[to].pos))
#endif
        nodes_00438F08[to].links[cluster] = from;
}

inline int routeIsClear(const Point3 &from, const Point3 &to)
{
    return worldHitscan(world, from, to - from, 1.0f, 3) < 0.0f;
}

// Makes a node at `p` and ties it to the lattice points in routeLinks that can be reached in a straight line.
inline int routeEdgeFrom(int node) { return (node - 512) / 512; }
inline int routeEdgeTo(int node) { return (node - 512) % 512; }

inline void routePlaceLinks(const Point3 &p)
{
    int i;
    for (i = 0; i < 16; i++) {
        if (routeLinks[i].node == -1)
            break;
        if (routeLinks[i].node < 512) {
            routeLinks[i].pos = nodes_00438F08[routeLinks[i].node].pos;
            routeLinks[i].dist = routeDistance(routeLinks[i].pos, p);
        } else {
            int b = routeEdgeTo(routeLinks[i].node);
            int a = routeEdgeFrom(routeLinks[i].node);
            const Point3 &from = nodes_00438F08[b].pos;
            const Point3 &to = nodes_00438F08[a].pos;
            float t = ((p.x - from.x) * (to.x - from.x) + (p.y - from.y) * (to.y - from.y) + (p.z - from.z) * (to.z - from.z)) /
                      routeDistanceSq(to, from);
            if (t >= 0.0f && t <= 1.0f) {
                Point3 at;
                at.x = from.x + t * (to.x - from.x);
                at.y = from.y + t * (to.y - from.y);
                at.z = from.z + t * (to.z - from.z);
                routeLinks[i].pos = at;
                routeLinks[i].dist = routeDistance(routeLinks[i].pos, p);
            } else {
                routeLinks[i].dist = ROUTE_FAR;
            }
        }
    }
    qsort(routeLinks, i, sizeof(RouteLink), rlcompare);
}

inline int routeConnect(const Point3 &p, int cluster)
{
    routePlaceLinks(p);
    int n = routeNewNode(p, cluster);
    int mid = -1;
    for (int i = 0; i < 16; i++) {
        if (routeLinks[i].node == -1 || routeLinks[i].dist == ROUTE_FAR)
            break;
        if (nodes_00438F08[n].count >= 12)
            break;
        if (!routeIsClear(p, routeLinks[i].pos))
            continue;
        if (routeLinks[i].node < 512) {
            int to = routeLinks[i].node;
            if (nodes_00438F08[to].count >= 12)
                continue;
            routeAddLink(n, to, routeLinks[i].dist, cluster);
        } else {
            int b = routeEdgeTo(routeLinks[i].node);
            int a = routeEdgeFrom(routeLinks[i].node);
            if (nodes_00438F08[b].count >= 12 || nodes_00438F08[a].count >= 12)
                continue;
            mid = routeNewNode(routeLinks[i].pos, cluster);
            routeAddLink(n, mid, routeLinks[i].dist, cluster);
            routeAddLink(mid, b, routeDistance(routeLinks[mid].pos, routeLinks[b].pos), cluster);
            routeAddLink(mid, a, routeDistance(routeLinks[mid].pos, routeLinks[a].pos), cluster);
        }
    }
    return n;
}

// The node of a new cluster that is just the place itself.
inline int routeMakePoint(const Point3 &p, int cluster)
{
    routeFindLinks(p);
    return routeConnect(p, cluster);
}

// The centre node of a new cluster that also has 8 nodes in a circle around it; mode 1: no further than one can see.
inline int routeMakeCircle(const Point3 &p, float radius, int mode, int cluster)
{
    routeFindLinks(p);
    int centre = routeNewNode(p, cluster);
    for (int i = 0; i < 8; i++) {
        Point3 dir = route_dirs[i];
        dir *= radius;
        if (mode == 1) {
            float t = worldHitscanWithObjects(world, p, dir, 1.0f, 0, 0, 0, 0);
            if (t > 0.0f)
                dir *= t;
        }
        Point3 at = p + dir;
        routeAddLink(centre, routeConnect(at, cluster), 0.0f, cluster);
    }
    return centre;
}

// The cluster of a place: a cached one that is near enough, or a new one. mode -1 = just the place itself, otherwise (what
// RouteQueue::f2C says) also 8 points in a circle of `radius` around it: 0 = any, 1 = no further than one can see (shoot),
// 2 = as 0.
inline int routeGetCluster(Point3 p, int mode, float radius)
{
    float nearest = ROUTE_FAR;
    int best = -1;
    for (int i = 0; i < 8; i++) {
        if (clustercache[i].state != mode)
            continue;
        float dist = fabs(clustercache[i].radius - radius) * 4.0 + routeDistance(clustercache[i].pos, p);
        if (dist < nearest) {
            nearest = dist;
            best = i;
        }
    }
    if (nearest < 24.0f) {
        clustercache[best].lastUsed = drawFrameNm;
        return best;
    }

    int c = routeNewCluster();
    clustercache[c].radius = radius;
    clustercache[c].pos = p;
    clustercache[c].lastUsed = drawFrameNm;
    clustercache[c].f1C = 0;
    if (mode == -1)
        clustercache[c].node = routeMakePoint(p, c);
    else
        clustercache[c].node = routeMakeCircle(p, radius, mode, c);
    clustercache[c].state = mode;
    return c;
}

inline void heapSwap(int a, int b)
{
    swap(heap[a], heap[b]);
    heap[a].node->heapIndex = a;
    heap[b].node->heapIndex = b;
}

inline int heapParent(int i) { return (i + 1) / 2 - 1; }

// Moves the entry `i` of the heap up until its parent is cheaper.
inline void heapUp(int i)
{
    while (i != 0 && heap[heapParent(i)].cost > heap[i].cost) {
        heapSwap(i, heapParent(i));
        i = heapParent(i);
    }
}

// Offers a way to node `n` that costs `cost` and comes from node `from`.
inline void routeReach(int n, int from, float cost)
{
    RouteLatticeNode *node = &nodes_00438F08[n];
    if (node->generation != route_generation) {
        node->generation = route_generation;
        node->heapIndex = -1;
    }
    if (node->heapIndex == -2)
        return;
    if (node->heapIndex == -1) {
        heap[heapcount].node = node;
        node->heapIndex = heapcount;
        heap[heapcount].cost = ROUTE_FAR;
        node->next = from;
        heapcount++;
    }
    if (cost < heap[node->heapIndex].cost) {
        heap[node->heapIndex].cost = cost;
        heapUp(nodes_00438F08[n].heapIndex);
    }
}

// Takes the cheapest node off the heap.
inline void routePop(int &n, float &cost)
{
    n = heap[0].node - nodes_00438F08;
    cost = heap[0].cost;
    heapcount--;
    heapSwap(0, heapcount);
    heap[heapcount].node->heapIndex = -2;
    int i = 0;
    int child = 1;
    while (child < heapcount - 1) {
        if (heap[child].cost > heap[child + 1].cost)
            child++;
        if (heap[i].cost > heap[child].cost) {
            heapSwap(i, child);
            i = child;
            child = i * 2 + 1;
        } else
            return;
    }
    if (child == heapcount - 1 && heap[i].cost > heap[child].cost)
        heapSwap(i, child);
}

inline void heapClear()
{
    route_generation++;
    heapcount = 0;
}

void routePlot(RouteQueue &q)
{
    int goal;
    q.from.z += 36.0f;
    q.to.z += 36.0f;
    int goalCluster = routeGetCluster(q.to, q.f2C, q.radius);
    int startCluster = routeGetCluster(q.from, -1, 0.0f);

    goal = clustercache[goalCluster].node;
    heapClear();
    routeReach(clustercache[startCluster].node, -1, 0.0f);
    while (heapcount) {
        int n;
        float cost;
        routePop(n, cost);
        RouteLatticeNode *node = &nodes_00438F08[n];
        if (n == goal) {
            int count = 0;
            for (int at = node->next; at != -1 && count < q.flag; at = nodes_00438F08[at].next) {
                q.buffer[count].x = (int)nodes_00438F08[at].pos.x;
                q.buffer[count].y = (int)nodes_00438F08[at].pos.y;
                count++;
            }
            for (int i = 0; i < count / 2; i++)
                swap(q.buffer[i], q.buffer[count - 1 - i]);
            if (count != q.flag)
            {
                q.buffer[count].x = -1;
                q.buffer[count].y = -1;
            }
            ((GameObject *)q.list.first->object)->msg_route(1);
            listRemove(q.list.first);
            return;
        }
        for (int i = 0; i < node->count; i++) {
            int to = node->neighbours[i].node();
            int parent = nodes_00438F08[to].parent;     // not used; retail reads this or count, heapIndex or next
            routeReach(to, n, cost + routeDistance(nodes_00438F08[n].pos, nodes_00438F08[to].pos));
        }
        int to = node->links[goalCluster];
        if (to != -1)
            routeReach(to, n, cost + routeDistance(nodes_00438F08[n].pos, nodes_00438F08[to].pos));
    }
    ((GameObject *)q.list.first->object)->msg_route(0);
    listRemove(q.list.first);
}
