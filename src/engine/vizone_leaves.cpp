// VIZone: visiting one leaf of the zone's BSP (its room is visited once per pass), and walking a room's actors.
#include "vipicksegment.h"
#include "vicollray.h"
#include "vicollsphere.h"
#include "viscene.h"

int VIZone::CollideLeaf(int leaf, VISceneCollVars &vars)
{
    int room = tree.leaves[leaf].room;
    VIZoneRoom &r = rooms[room];
    int result = 0;
    if (r.stamp != vars.pass) {
        r.stamp = vars.pass;
        if (CollideRoom(room, vars)) {
            result = 1;
            vars.to = vars.sphere->GetHitPoint();
        }
    }
    return result;
}

int VIZone::CollideLeaf(int leaf, VISceneCollRayVars &vars)
{
    int room = tree.leaves[leaf].room;
    VIZoneRoom &r = rooms[room];
    int result = 0;
    if (r.stamp != vars.pass) {
        r.stamp = vars.pass;
        if (CollideRoom(room, vars)) {
            result = 1;
            vars.to = vars.ray->GetHitPoint();
        }
    }
    return result;
}

int VIZone::PickLeaf(int leaf, VIScenePickVars &vars)
{
    int room = tree.leaves[leaf].room;
    VIZoneRoom &r = rooms[room];
    int result = 0;
    if (r.stamp != vars.pass) {
        r.stamp = vars.pass;
        if (PickRoom(room, vars)) {
            result = 1;
            vars.to = vars.segment->GetHitPoint();
        }
    }
    return result;
}

int VIZone::QueryProximalLeaf(int leaf, VISceneProxQueryVars &vars)
{
    int room = tree.leaves[leaf].room;
    VIZoneRoom &r = rooms[room];
    if (r.stamp != vars.pass) {
        r.stamp = vars.pass;
        if (QueryProximalRoom(room, vars) < 0)
            return -1;
    }
    return 0;
}

int VIZone::QueryVolumeLeaf(int leaf, VISceneBBoxQueryVars &vars)
{
    int room = tree.leaves[leaf].room;
    VIZoneRoom &r = rooms[room];
    if (r.stamp != vars.pass) {
        r.stamp = vars.pass;
        if (QueryVolumeRoom(room, vars) < 0)
            return -1;
    }
    return 0;
}

int VIZone::QueryEmittersLeaf(int leaf, VISceneEmitterQueryVars &vars)
{
    int room = tree.leaves[leaf].room;
    VIZoneRoom &r = rooms[room];
    if (r.stamp != vars.pass) {
        r.stamp = vars.pass;
        if (QueryEmittersRoom(room, vars) < 0)
            return -1;
    }
    return 0;
}

int VIZone::QueryIntersectionLeaf(int leaf, VISceneIntersectVars &vars)
{
    int room = tree.leaves[leaf].room;
    VIZoneRoom &r = rooms[room];
    if (r.stamp != vars.pass) {
        r.stamp = vars.pass;
        if (QueryIntersectionRoom(room, vars) < 0)
            return -1;
    }
    return 0;
}

int VIZone::QueryVisibleLeaf(int leaf, VISceneVisQueryVars &vars)
{
    int room = tree.leaves[leaf].room;
    VIZoneRoom &r = rooms[room];
    if (r.stamp != vars.pass) {
        r.stamp = vars.pass;
        if ((r.flags & 1) || !vars.frustumOnly) {
            if (QueryVisibleRoom(room, vars) < 0)
                return -1;
        }
    }
    return 0;
}

int VIZone::RenderLeaf(int leaf, VISceneRendVars &vars)
{
    int room = tree.leaves[leaf].room;
    VIZoneRoom &r = rooms[room];
    if (r.stamp != vars.pass) {
        r.stamp = vars.pass;
        if ((r.flags & 1) || !vars.byPortals) {
            if (RenderRoom(room, vars) < 0)
                return -1;
        }
    }
    return 0;
}

int VIZone::StreamRoomOut(int room, VISceneStreamVars &vars)
{
    if (rooms[room].sprite != -1)
        vars.scene->ReleaseSprite(rooms[room].sprite);
    rooms[room].sprite = -1;
    rooms[room].flags |= 2;
    return 0;
}

int VIZone::QueryVolumeRoom(int room, VISceneBBoxQueryVars &vars)
{
    ptrint node = rooms[room].first;
    while (node != -1) {
        if (vars.scene->QueryVolumeActor(((VIScene::VISceneOccup *)node)->actor, vars.box, *vars.query) < 0)
            return -1;
        node = ((VIScene::VISceneOccup *)node)->nextInRoom;
    }
    return 0;
}

int VIZone::QueryVisibleRoom(int room, VISceneVisQueryVars &vars)
{
    if (QueryThroughPortals(room, vars) < 0)
        return -1;
    ptrint node = rooms[room].first;
    while (node != -1) {
        if (vars.scene->QueryVisibleActor(((VIScene::VISceneOccup *)node)->actor, vars.sphere, *vars.query) < 0)
            return -1;
        node = ((VIScene::VISceneOccup *)node)->nextInRoom;
    }
    return 0;
}
