// VIScene: what is asked of its sprites and actors.
#include "viscenefilter.h"
#include "viloader.h"

int VIScene::CopySprite(int index, int from)
{
    return sprites[index]->Copy(*this, raster, sound, *collide, from);
}

int VIScene::SetTimeOfDay(float newHour)
{
    newHour = newHour < 0.0f ? 0.0f : newHour;
    newHour = newHour > 23.99999f ? 23.99999f : newHour;
    hour = newHour;
    return 0;
}

int VIScene::CollideSprite(VICollSphere &sphere, VISceneFilter &filter, int index)
{
    int hit = sprites[index]->Collide(sphere, filter, *this, *collide);
    if (hit) {
        filter.actor = -1;
        filter.sprite = index;
        filter.attachment = -1;
    }
    return hit;
}

int VIScene::CollideSprite(VICollRay &ray, VISceneFilter &filter, int index)
{
    int hit = sprites[index]->Collide(ray, filter, *this, *collide);
    if (hit) {
        filter.actor = -1;
        filter.sprite = index;
        filter.attachment = -1;
    }
    return hit;
}

int VIScene::PickSprite(VIPickSegment &segment, VISceneFilter &filter, int index)
{
    int hit = sprites[index]->Pick(segment, filter, *this, *raster);
    if (hit) {
        filter.actor = -1;
        filter.sprite = index;
        filter.attachment = -1;
    }
    return hit;
}

int VIScene::QueryIntersectionSprite(int index, VIBBox &box, const VIMatrix44 &transform, VIQueryTriList &list)
{
    return sprites[index]->QueryIntersection(box, list, transform, *this);
}

int VIScene::RemoveAllActors()
{
    for (ptrint i = actors.Begin(); i != actors.End(); i = actors.Next(i))
        RemoveActor(i);
    return 0;
}

int VIScene::UpdateAllActors()
{
    for (ptrint i = actors.Begin(); i != actors.End(); i = actors.Next(i)) {
        if (UpdateActor(i) < 0)
            return -1;
    }
    return 0;
}

int VIScene::UpdateActors()
{
    for (int i = 0; i < updateCount; i++) {
        if (UpdateActor(updates[i]) < 0)
            return -1;
    }
    updateCount = 0;
    return 0;
}

int VIScene::StreamInCompleteActor(ptrint actor, VISceneStreamVars &)
{
    ((VIActor *)actor)->flags &= ~4;
    updates[updateCount] = actor;
    updateCount++;
    return 0;
}

int VIScene::StreamHaltStaticActor(ptrint index, VISceneStreamVars &vars)
{
    VIActor *actor = (VIActor *)index;
    if (actor->transfer != -1) {
        if (vars.loader->Release(actor->transfer, *this) < 0)
            return -1;
        actor->transfer = -1;
    }
    return 0;
}
