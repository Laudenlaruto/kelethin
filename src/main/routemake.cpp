// routeMakeLattice (unit main/routeClear).
#include "creature.h"
#include "routenode.h"

extern Point3 route_dirs[8];

template <class T> void swap(T &a, T &b);
int worldCanPass(_worldHeader *w, Point3 from, Point3 to, float radius, int mask);

// Everything needed is here, but reading the cycle counter has no C++ form: retail has four `mfc0 v0, $9` whose results are not
// used (the time of the three steps, probably for a message that was taken out). Accepted by the owner, 2026-12-28.
inline int cycleCount()
{
    int count;
#ifdef FAYDARK_PC
    count = 0;                  // PC64: the processor's cycle counter; what is read here is not used
#else
    __asm__ volatile("mfc0 %0,$9" : "=r"(count));
#endif
    return count;
}

// Whether the way from a to c is hardly longer over b.
inline int routeIsOnWay(const Point3 &a, const Point3 &b, const Point3 &c, float factor)
{
    return routeDistance(a, b) + routeDistance(b, c) < routeDistance(a, c) * factor;
}

// Ties every node of the lattice to the nearest nodes (12 at most) that one can walk to and that do not lie behind another
// neighbour, then takes the ways out again that are hardly shorter than the way over a third node.
void routeMakeLattice()
{
    nodecount = nodeused;
    for (int n = 0; n < nodecount; n++) {
        short nearest[12];
        float dist[12];
        cycleCount();
        for (int i = 0; i < 12; i++) {
            nearest[i] = -1;
            dist[i] = 1e10f;
        }
        for (int m = 0; m < nodecount; m++) {
            if (n == m)
                continue;
            float d = routeDistanceSq(nodes_00438F08[n].pos, nodes_00438F08[m].pos);
            short node = m;
            for (int i = 0; i < 12; i++) {
                if (d < dist[i]) {
                    swap(d, dist[i]);
                    swap(node, nearest[i]);
                }
            }
        }
        cycleCount();
        nodes_00438F08[n].count = 0;
        cycleCount();
        for (int i = 0; i < 12; i++) {
            if (nodes_00438F08[n].count == 12)
                break;
            if (nearest[i] == -1)
                break;
            Point3 from = nodes_00438F08[n].pos;
            Point3 to = nodes_00438F08[nearest[i]].pos;
            if (worldCanPass(world, from, to, 6.0f, 3)) {
                int free = 1;
                for (int k = 0; k < nodes_00438F08[n].count && free; k++) {
                    int other = nodes_00438F08[n].neighbours[k].node();
                    if (routeIsOnWay(nodes_00438F08[n].pos, nodes_00438F08[nearest[i]].pos, nodes_00438F08[other].pos, 1.1f) ||
                        routeIsOnWay(nodes_00438F08[n].pos, nodes_00438F08[other].pos, nodes_00438F08[nearest[i]].pos, 1.1f))
                        free = 0;
                }
                if (free) {
                    routeAddNeighbour(n, nearest[i]);
                }
            }
        }
        cycleCount();
    }
    for (int n = 0; n < nodecount; n++) {
        for (int i = 0; i < nodes_00438F08[n].count; i++) {
            int a = nodes_00438F08[n].neighbours[i].node();
            for (int j = 0; j < nodes_00438F08[a].count; j++) {
                int c = nodes_00438F08[a].neighbours[j].node();
                if (c == n)
                    continue;
                for (int k = 0; k < nodes_00438F08[n].count; k++) {
                    if (nodes_00438F08[n].neighbours[k].node() == c &&
                        routeIsOnWay(nodes_00438F08[n].pos, nodes_00438F08[a].pos, nodes_00438F08[c].pos, 1.25f)) {
                        for (int m = k + 1; m < nodes_00438F08[n].count; m++)
                            nodes_00438F08[n].neighbours[m - 1] = nodes_00438F08[n].neighbours[m];
                        nodes_00438F08[n].count--;
                        if (k <= i)
                            i--;
                    }
                }
            }
        }
    }
    for (int i = 0; i < 8; i++)
        route_dirs[i] = Point3(icos(i << 13), isin(i << 13), 0.0f);
}
