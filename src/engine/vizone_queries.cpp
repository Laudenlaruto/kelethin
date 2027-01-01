// VIZone: the whole-zone forms of the queries, which start at the root leaf when the zone has one, else at room 0.
#define VIARRAY_SIZE
#include "vicollide.h"
#include "viscene.h"

int VIZone::InsertActor(VISceneInsertVars &vars)
{
    if (tree.nodes.size) {
        if (InsertActor(0, vars) < 0)
            return -1;
    } else {
        if (InsertActor(0x40000000, vars) < 0)
            return -1;
    }
    return 0;
}

int VIZone::Stream(VISceneStreamRadialVars &vars)
{
    if (tree.nodes.size) {
        if (Stream(0, vars) < 0)
            return -1;
    } else {
        if (Stream(0x40000000, vars) < 0)
            return -1;
    }
    return 0;
}

int VIZone::QueryProximal(VISceneProxQueryVars &vars)
{
    if (tree.nodes.size) {
        if (QueryProximal(0, vars) < 0)
            return -1;
    } else {
        if (QueryProximal(0x40000000, vars) < 0)
            return -1;
    }
    return 0;
}

int VIZone::QueryVisible(VISceneVisQueryVars &vars)
{
    if (tree.nodes.size) {
        if (QueryVisible(0, vars) < 0)
            return -1;
    } else {
        if (QueryVisible(0x40000000, vars) < 0)
            return -1;
    }
    return 0;
}

int VIZone::QueryVolume(VISceneBBoxQueryVars &vars)
{
    if (tree.nodes.size) {
        if (QueryVolume(0, vars) < 0)
            return -1;
    } else {
        if (QueryVolume(0x40000000, vars) < 0)
            return -1;
    }
    return 0;
}

int VIZone::QueryEmitters(VISceneEmitterQueryVars &vars)
{
    if (tree.nodes.size) {
        if (QueryEmitters(0, vars) < 0)
            return -1;
    } else {
        if (QueryEmitters(0x40000000, vars) < 0)
            return -1;
    }
    return 0;
}

int VIZone::Stream(VISceneBBoxStreamVars &vars)
{
    if (tree.nodes.size) {
        if (Stream(0, vars) < 0)
            return -1;
    } else {
        if (Stream(0x40000000, vars) < 0)
            return -1;
    }
    vars.scene->UpdateActors();
    return 0;
}

int VIZone::Collide(VISceneCollVars &vars)
{
    int result = 0;
    if (preTranslations.Size() > 0) {
        if (vars.collide->SetPreTranslations(preTranslations.Size(), preTranslations.Data()) < 0)
            return -1;
    }
    if (tree.nodes.size) {
        if (Collide(0, vars))
            result = 1;
    } else {
        result = Collide(0x40000000, vars) != 0;
    }
    return result;
}

int VIWorld::Collide(VISceneCollVars &vars)
{
    vars.pass = tree.stamp;
    int result = 0;
    if (tree.nodes.size) {
        if (Collide(0, vars))
            result = 1;
    } else {
        result = Collide(0x40000000, vars) != 0;
    }
    tree.stamp++;
    return result;
}

int VIZone::Collide(VISceneCollRayVars &vars)
{
    int result = 0;
    if (preTranslations.Size() > 0) {
        if (vars.collide->SetPreTranslations(preTranslations.Size(), preTranslations.Data()) < 0)
            return -1;
    }
    if (tree.nodes.size) {
        if (Collide(0, vars))
            result = 1;
    } else {
        result = Collide(0x40000000, vars) != 0;
    }
    return result;
}

int VIWorld::Collide(VISceneCollRayVars &vars)
{
    vars.pass = tree.stamp;
    int result = 0;
    if (tree.nodes.size) {
        if (Collide(0, vars))
            result = 1;
    } else {
        result = Collide(0x40000000, vars) != 0;
    }
    tree.stamp++;
    return result;
}
