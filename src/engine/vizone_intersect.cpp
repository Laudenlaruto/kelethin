// VIZone: what a segment runs into.
#include "viworld.h"
#include "vicollide.h"

int VIZone::QueryIntersection(VISceneIntersectVars &vars)
{
    VIArray<VIVect3> &moves = preTranslations;
    if (moves.size > 0 && vars.collide->SetPreTranslations(moves.size, moves.data) < 0)
        return -1;
    if (tree.nodes.size) {
        if (QueryIntersection(0, vars) < 0)
            return -1;
    } else {
        if (QueryIntersection(0x40000000, vars) < 0)
            return -1;
    }
    return 0;
}
