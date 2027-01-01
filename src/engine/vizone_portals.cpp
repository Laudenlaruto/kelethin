// VIZone: from room to room through the doors that can be seen.
#define VIPLANE_CTOR
#include "vicamera.h"
#include "viscene.h"

int VIZone::RenderThroughPortals(int room, VISceneRendVars &vars)
{
    int numCorners;
    VIVect3 *corners;
    VIPlane plane;
    VIZoneRoom &from = rooms[room];
    VIVect3 *vertices = from.vertices;
    int count;
    for (int i = 0; i < from.portalCount; i++, vertices += count) {
        count = from.portals[i].count;
        int behind = from.portals[i].room;
        if (from.portals[i].flags & 1)
            continue;
        float distance = vars.camera->Location().Dot(from.portals[i].plane.n) + from.portals[i].plane.d;
        if (distance < 0.0f)
            continue;
        int close = distance < 0.02f ? 1 : 0;
        if (!close && !vars.clip->ClipByTop(count, vertices, numCorners, &corners))
            continue;
        if (rooms[behind].Exists()) {
            if (!close) {
                if (vars.clip->PushPortal(*vars.camera, numCorners, corners) < 0)
                    return -1;
                vars.clip->GetTop(vars.numCorners, &vars.corners, vars.numPlanes, &vars.planes);
            }
            from.portals[i].flags |= 1;
            if (RenderRoom(behind, vars) < 0)
                return -1;
            if (!close) {
                if (vars.clip->Pop() < 0)
                    return -1;
                vars.clip->GetTop(vars.numCorners, &vars.corners, vars.numPlanes, &vars.planes);
            }
            from.portals[i].flags &= ~1;
        } else if (!vars.depth) {
            if (vars.world->RenderByFrustum(vars))
                return -1;
        }
    }
    return 0;
}

// vizone_leaves.cpp has the one that is called.
inline int VIZone::QueryVisibleRoom(int room, VISceneVisQueryVars &vars)
{
    if (QueryThroughPortals(room, vars) < 0)
        return -1;
    for (ptrint i = rooms[room].first; i != -1; i = ((VIScene::VISceneOccup *)i)->nextInRoom) {
        if (vars.scene->QueryVisibleActor(((VIScene::VISceneOccup *)i)->actor, vars.sphere, *vars.query) < 0)
            return -1;
    }
    return 0;
}

int VIZone::QueryThroughPortals(int room, VISceneVisQueryVars &vars)
{
    int i;
    VIVect3 *vertices;
    int numCorners;
    VIVect3 *corners;
    VIPlane plane;
    VIZoneRoom &from = rooms[room];
    vertices = from.vertices;
    int count;
    for (i = 0; i < from.portalCount; i++, vertices += count) {
        count = from.portals[i].count;
        int behind = from.portals[i].room;
        if (from.portals[i].flags & 1)
            continue;
        if (vars.sphere.c.Dot(from.portals[i].plane.n) + from.portals[i].plane.d < 0.0f)
            continue;
        if (!vars.clip->ClipByTop(count, vertices, numCorners, &corners))
            continue;
        if (vars.clip->PushPortal(vars.sphere.c, vars.sphere.r, numCorners, corners, from.portals[i].plane) < 0)
            return -1;
        vars.clip->GetTop(vars.numCorners, &vars.corners, vars.numPlanes, &vars.planes);
        from.portals[i].flags |= 1;
        if (rooms[behind].Exists()) {
            if (QueryVisibleRoom(behind, vars) < 0)
                return -1;
        } else if (!vars.depth) {
            if (vars.world->QueryVisible(vars) < 0)
                return -1;
        }
        if (vars.clip->Pop() < 0)
            return -1;
        vars.clip->GetTop(vars.numCorners, &vars.corners, vars.numPlanes, &vars.planes);
        from.portals[i].flags &= ~1;
    }
    return 0;
}
