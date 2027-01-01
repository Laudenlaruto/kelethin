// VIWorld::Pick.
#include "viworld.h"

int VIWorld::Pick(VIScenePickVars &vars)
{
    int result = 0;
    vars.pass = tree.stamp;
    if (tree.nodes.size) {
        if (Pick(0, vars))
            result = 1;
    } else {
        result = Pick(0x40000000, vars) != 0;
    }
    tree.stamp++;
    return result;
}
