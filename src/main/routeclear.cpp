// Route lattice (unit main/routeClear).
#include "creature.h"
#include "routenode.h"

void routeClear()
{
    int free;
    int i;
    int j;
    nodecount = 0;
    nodeused = 0;
    for (i = 0; i < 512; i++) {
        nodes_00438F08[i].generation = -1;
        if (i == 511)
            nodes_00438F08[i].next = -1;
        else
            nodes_00438F08[i].next = i + 1;
        nodes_00438F08[i].parent = -2;
        for (j = 7; j >= 0; j--)
            nodes_00438F08[i].links[j] = -1;
    }
    free = -2;
    for (j = 7; j >= 0; j--)
        clustercache[j].state = free;
    freeroot = 0;
}

// Adds a node to the lattice, 36 units above the ground.
void routeAddNode(Point3 p)
{
    int n = routeNewNode(p, -1);
    nodes_00438F08[n].pos.z = worldFindHeight(world, p, 6.0f) + 36.0f;
}

// Debug view of the lattice: a sprite on every node (node 9 bigger and yellow) and a line to each neighbour.
void routeDrawLattice()
{
    for (int n = 0; n < nodecount; n++) {
        if (n != 9)
            P_FaceSprite(nodes_00438F08[n].pos, 1000.0f, 10000.0f, 64, 255, 64, 16, haloTexture1, 0, 2);
        else
            P_FaceSprite(nodes_00438F08[n].pos, 2000.0f, 10000.0f, 255, 255, 64, 16, haloTexture1, 0, 2);
        for (int i = 0; i < nodes_00438F08[n].count; i++) {
            Point3 to = nodes_00438F08[nodes_00438F08[n].neighbours[i].node()].pos;
            P_Line(nodes_00438F08[n].pos, to, 64, 255, 64, 32, 64, 255, 64, 0, 1000.0f);
        }
    }
}
