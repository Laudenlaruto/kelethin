// routeUnrollVnode (unit main/routeClear).
#include "creature.h"
#include "route.h"

// Frees node `n` and everything that was hanging off it.
void routeUnrollVnode(int n)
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
