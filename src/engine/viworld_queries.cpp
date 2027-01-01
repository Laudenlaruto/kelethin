// VIWorld: the whole-world forms of the queries, which start at the root (or at no particular zone) and count the pass.
#include "viworld.h"

int VIWorld::InsertActor(VISceneInsertVars &vars)
{
    vars.pass = tree.stamp;
    if (tree.nodes.size) {
        if (InsertActor(0, vars) < 0)
            return -1;
    } else {
        if (InsertActor(0x40000000, vars) < 0)
            return -1;
    }
    tree.stamp++;
    return 0;
}

int VIWorld::QueryEmitters(VISceneEmitterQueryVars &vars)
{
    vars.pass = tree.stamp;
    if (tree.nodes.size) {
        if (QueryEmitters(0, vars) < 0)
            return -1;
    } else {
        if (QueryEmitters(0x40000000, vars) < 0)
            return -1;
    }
    tree.stamp++;
    return 0;
}

int VIWorld::QueryIntersection(VISceneIntersectVars &vars)
{
    vars.pass = tree.stamp;
    if (tree.nodes.size) {
        if (QueryIntersection(0, vars) < 0)
            return -1;
    } else {
        if (QueryIntersection(0x40000000, vars) < 0)
            return -1;
    }
    tree.stamp++;
    return 0;
}

int VIWorld::QueryProximal(VISceneProxQueryVars &vars)
{
    vars.pass = tree.stamp;
    if (tree.nodes.size) {
        if (QueryProximal(0, vars) < 0)
            return -1;
    } else {
        if (QueryProximal(0x40000000, vars) < 0)
            return -1;
    }
    tree.stamp++;
    return 0;
}

int VIWorld::QueryVolume(VISceneBBoxQueryVars &vars)
{
    vars.pass = tree.stamp;
    if (tree.nodes.size) {
        if (QueryVolume(0, vars) < 0)
            return -1;
    } else {
        if (QueryVolume(0x40000000, vars) < 0)
            return -1;
    }
    tree.stamp++;
    return 0;
}

int VIWorld::RenderByVolume(VISceneRendVars &vars)
{
    vars.pass = tree.stamp;
    if (tree.nodes.size) {
        if (RenderByVolume(0, vars) < 0)
            return -1;
    } else {
        if (RenderByVolume(0x40000000, vars) < 0)
            return -1;
    }
    tree.stamp++;
    return 0;
}

int VIWorld::Stream(VISceneBBoxStreamVars &vars)
{
    vars.pass = tree.stamp;
    if (tree.nodes.size) {
        if (Stream(0, vars) < 0)
            return -1;
    } else {
        if (Stream(0x40000000, vars) < 0)
            return -1;
    }
    tree.stamp++;
    return 0;
}

int VIWorld::Stream(VISceneStreamRadialVars &vars)
{
    vars.pass = tree.stamp;
    if (tree.nodes.size) {
        if (Stream(0, vars) < 0)
            return -1;
    } else {
        if (Stream(0x40000000, vars) < 0)
            return -1;
    }
    tree.stamp++;
    return 0;
}

int VIWorld::QueryVisible(VISceneVisQueryVars &vars)
{
    vars.pass = tree.stamp;
    vars.depth++;
    if (tree.nodes.size) {
        if (QueryVisible(0, vars) < 0)
            return -1;
    } else {
        if (QueryVisible(0x40000000, vars) < 0)
            return -1;
    }
    vars.depth = 0;
    tree.stamp++;
    return 0;
}
