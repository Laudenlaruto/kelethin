// VIGroupSprite: what is done for each of its members, at its place in the group.
#define VIMATRIX44_CTOR
#include "vicollide.h"
#include "viscene.h"
#include "vicamera.h"
#include "viraster_class.h"

extern "C" void sceVu0CopyMatrix(VIMatrix44 *to, const VIMatrix44 *from);

class VIPickSegment;
class VISceneFilter;
class VICamera;
class VICollSphere;
class VICollRay;
class VIQueryTriList;
class VIScene;

int VIGroupSprite::Raster(VICamera &camera, VIScene &scene, VIRaster &raster, unsigned int flags)
{
    VIMatrix44 world;
    VIMatrix44 local;
    VIMatrix44 place;
    int result = 0;
    sceVu0CopyMatrix(&world, &raster.GetModelView());
    for (int i = 0; i < count; i++) {
        local.Transform(members[i].position, members[i].scale, members[i].hpr);
        place.Mul(local, world);
        raster.SetModelView(place);
        if (scene.RasterSprite(camera, members[i].sprite, flags))
            result = 1;
    }
    return result;
}

int VIGroupSprite::Collide(VICollSphere &sphere, VISceneFilter &filter, VIScene &scene, VICollide &collide)
{
    VIMatrix44 world;
    VIMatrix44 local;
    VIMatrix44 place;
    sceVu0CopyMatrix(&world, &collide.GetWorld());
    for (int i = 0; i < count; i++) {
        local.Transform(members[i].position, members[i].scale, members[i].hpr);
        place.Mul(local, world);
        collide.SetWorld(place);
        if (scene.Sprite(members[i].sprite)->Collide(sphere, filter, scene, collide))
            return 1;
    }
    return 0;
}

int VIGroupSprite::Collide(VICollRay &ray, VISceneFilter &filter, VIScene &scene, VICollide &collide)
{
    VIMatrix44 world;
    VIMatrix44 local;
    VIMatrix44 place;
    sceVu0CopyMatrix(&world, &collide.GetWorld());
    for (int i = 0; i < count; i++) {
        local.Transform(members[i].position, members[i].scale, members[i].hpr);
        place.Mul(local, world);
        collide.SetWorld(place);
        if (scene.Sprite(members[i].sprite)->Collide(ray, filter, scene, collide))
            return 1;
    }
    return 0;
}

int VIGroupSprite::Pick(VIPickSegment &segment, VISceneFilter &filter, VIScene &scene, VIRaster &raster)
{
    VIMatrix44 world;
    VIMatrix44 local;
    VIMatrix44 place;
    sceVu0CopyMatrix(&world, &raster.GetModelView());
    for (int i = 0; i < count; i++) {
        local.Transform(members[i].position, members[i].scale, members[i].hpr);
        place.Mul(local, world);
        raster.SetModelView(place);
        if (scene.Sprite(members[i].sprite)->Pick(segment, filter, scene, raster))
            return 1;
    }
    return 0;
}

int VIGroupSprite::QueryEmitters(VIScene &scene, const VIMatrix44 &world, VIEmitterQuery &query)
{
    VIMatrix44 local;
    VIMatrix44 place;
    for (int i = 0; i < count; i++) {
        local.Transform(members[i].position, members[i].scale, members[i].hpr);
        place.Mul(local, world);
        query.sprite = members[i].sprite;
        if (scene.Sprite(members[i].sprite)->QueryEmitters(scene, place, query) < 0)
            return -1;
    }
    return 0;
}

int VIGroupSprite::QueryIntersection(const VIBBox &box, VIQueryTriList &triangles, const VIMatrix44 &world, VIScene &scene)
{
    VIMatrix44 local;
    VIMatrix44 place;
    for (int i = 0; i < count; i++) {
        local.Transform(members[i].position, members[i].scale, members[i].hpr);
        place.Mul(local, world);
        if (scene.Sprite(members[i].sprite)->QueryIntersection(box, triangles, place, scene) < 0)
            return -1;
    }
    return 0;
}
