// VIZone: testing what a room holds (its own sprite once per pass, then the actors in it), and the pick of a whole zone.
#define VIARRAY_SIZE
#include "viscene.h"
#include "vicollide.h"
#include "viraster_class.h"

int VIZone::Pick(VIScenePickVars &vars)
{
    int result = 0;
    if (preTranslations.Size() > 0) {
        if (vars.raster->SetPreTranslations(preTranslations.Size(), preTranslations.Data(), VIVect3()) < 0)
            return -1;
    }
    if (tree.nodes.size) {
        if (Pick(0, vars))
            result = 1;
    } else {
        result = Pick(0x40000000, vars) != 0;
    }
    return result;
}

int VIZone::CollideRoom(int room, VISceneCollVars &vars)
{
    int result = 0;
    if (rooms[room].renderStamp != vars.scene->stamp) {
        int sprite = rooms[room].sprite;
        rooms[room].renderStamp = vars.scene->stamp;
        if (sprite != -1) {
            vars.collide->SetWorld(IdentityMatrix);
            result = vars.scene->CollideSprite(*vars.sphere, *vars.filter, sprite) != 0;
        }
    }
    ptrint occup = rooms[room].first;
    while (occup != -1) {
        if (vars.scene->CollideActor(*vars.sphere, *vars.filter, ((VIScene::VISceneOccup *)occup)->actor))
            result = 1;
        occup = ((VIScene::VISceneOccup *)occup)->nextInRoom;
    }
    return result;
}

int VIZone::CollideRoom(int room, VISceneCollRayVars &vars)
{
    int result = 0;
    if (rooms[room].renderStamp != vars.scene->stamp) {
        int sprite = rooms[room].sprite;
        rooms[room].renderStamp = vars.scene->stamp;
        if (sprite != -1) {
            vars.collide->SetWorld(IdentityMatrix);
            result = vars.scene->CollideSprite(*vars.ray, *vars.filter, sprite) != 0;
        }
    }
    ptrint occup = rooms[room].first;
    while (occup != -1) {
        if (vars.scene->CollideActor(*vars.ray, *vars.filter, ((VIScene::VISceneOccup *)occup)->actor))
            result = 1;
        occup = ((VIScene::VISceneOccup *)occup)->nextInRoom;
    }
    return result;
}

int VIZone::PickRoom(int room, VIScenePickVars &vars)
{
    int result = 0;
    if (rooms[room].renderStamp != vars.scene->stamp) {
        int sprite = rooms[room].sprite;
        rooms[room].renderStamp = vars.scene->stamp;
        if (sprite != -1) {
            vars.raster->SetModelView(IdentityMatrix);
            result = vars.scene->PickSprite(*vars.segment, *vars.filter, sprite);
        }
    }
    ptrint occup = rooms[room].first;
    while (occup != -1) {
        if (vars.scene->PickActor(*vars.segment, *vars.filter, ((VIScene::VISceneOccup *)occup)->actor))
            result = 1;
        occup = ((VIScene::VISceneOccup *)occup)->nextInRoom;
    }
    return result;
}

int VIZone::QueryProximalRoom(int room, VISceneProxQueryVars &vars)
{
    if (rooms[room].bounds.CullIntersect(vars.sphere))
        return 0;
    ptrint occup = rooms[room].first;
    while (occup != -1) {
        if (vars.scene->QueryProximalActor(((VIScene::VISceneOccup *)occup)->actor, vars.sphere, *vars.query) < 0)
            return -1;
        occup = ((VIScene::VISceneOccup *)occup)->nextInRoom;
    }
    return 0;
}

int VIZone::QueryIntersectionRoom(int room, VISceneIntersectVars &vars)
{
    if (rooms[room].renderStamp != vars.scene->stamp) {
        rooms[room].renderStamp = vars.scene->stamp;
        if (rooms[room].sprite != -1) {
            if (vars.scene->QueryIntersectionSprite(rooms[room].sprite, vars.box, IdentityMatrix, *vars.list) < 0)
                return -1;
        }
    }
    ptrint occup = rooms[room].first;
    while (occup != -1) {
        if (vars.scene->QueryIntersectionActor(((VIScene::VISceneOccup *)occup)->actor, vars.box, *vars.filter, *vars.list) < 0)
            return -1;
        occup = ((VIScene::VISceneOccup *)occup)->nextInRoom;
    }
    return 0;
}

int VIZoneRoom::Vertex(VIVect3 &v)
{
    vertices[vertexCount] = v;
    vertexCount++;
    portals[portalCount].count++;
    return 0;
}
