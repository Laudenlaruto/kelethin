// VIScene: making, changing and finding actors.
#include "../ptrint.h"
#include "vihsprite.h"
#include "vicollide.h"
#include "visounddevice.h"
#include "viraster_class.h"
#include "viloader.h"
#include "vipicksegment.h"
#include "viscenefilter.h"
#include "viscene.h"

ptrint VIScene::CreateActor(const VIVect3 &at, const VIVect3 &rotation, float scale, int sprite)
{
    ptrint index = actors.Add();
    if (index < 0)
        return -1;
    VIActor *actor = (VIActor *)index;
    actor->location = at;
    actor->rotation = rotation;
    actor->stamp = 0;
    actor->flags = 0;
    actor->firstOccup = -1;
    actor->lastOccup = -1;
    actor->id = 0;
    actor->scale = scale;
    actor->sprite = sprite;
    actor->color.Set(0.0f, 0.0f, 0.0f, 1.0f);
    actor->resource = 0;
    actor->transfer = -1;
    actor->lighting = -1;
    UseSprite(actor, sprite);
    return UpdateActor(index) < 0 ? -1 : index;
}

ptrint VIScene::CreateStaticProxyActor(const VIVect3 &at, const VIVect3 &rotation, float scale, unsigned int resource, VIColor32 &color)
{
    ptrint index = actors.Add();
    if (index < 0)
        return -1;
    VIActor *actor = (VIActor *)index;
    actor->location = at;
    actor->firstOccup = -1;
    actor->lastOccup = -1;
    actor->sprite = -1;
    actor->transfer = -1;
    actor->lighting = -1;
    actor->flags = 12;
    actor->resource = resource;
    actor->rotation = rotation;
    actor->stamp = 0;
    actor->id = 0;
    actor->scale = scale;
    actor->color.Set(color);
    return UpdateProxyActor(index) < 0 ? -1 : index;
}

int VIScene::CalcActorBBox(ptrint index, VIBBox &out) const
{
    VIActor *actor = (VIActor *)index;
    VIBBox box;
    VIVect3 corners[8];
    if (!(actor->flags & 4)) {
        box = sprites[actor->sprite]->bounds;
        box.Transform(actor->matrix, corners);
        for (int i = 0; i < 8; i++)
            out.Bound(i == 0, corners[i]);
    } else {
        out.Bound(1, actor->location);
    }
    return 0;
}

int VIScene::SetActorSprite(ptrint index, int sprite)
{
    VIActor *actor = (VIActor *)index;
    if (ReleaseSprite(actor->sprite) < 0)
        return -1;
    actor->sprite = sprite;
    UseSprite(actor, sprite);
    return UpdateActor(index) < 0 ? -1 : 0;
}

int VIScene::ReplaceProxyActor(ptrint index, int sprite)
{
    VIActor *actor = (VIActor *)index;
    actor->sprite = sprite;
    UseSprite(actor, sprite);
    if (UpdateActor(index) < 0)
        return -1;
    actor->flags &= ~4;
    return 0;
}

int VIScene::PickActor(VIPickSegment &segment, VISceneFilter &filter, ptrint index)
{
    VIActor *actor = (VIActor *)index;
    int hit = 0;
    if (actor->stamp != stamp && !(actor->flags & 5)) {
        actor->stamp = stamp;
        if (!filter.FilterActor(*this, index)) {
            int sprite = actor->sprite;
            if (!raster->Cull(segment, actor->bounds)) {
                raster->SetModelView(actor->matrix);
                lighting = actor->lighting;
                lightingBuffer = -1;
                raster->SetStaticLighting(actor->color);
                hit = sprites[sprite]->Pick(segment, filter, *this, *raster);
                if (hit) {
                    filter.actor = index;
                    filter.sprite = sprite;
                    filter.attachment = -1;
                }
                lighting = -1;
                lightingBuffer = -1;
            }
        }
    }
    return hit;
}

int VIScene::QueryVisibleActor(ptrint index, VISphere &sphere, VISceneQuery &query)
{
    VIActor *actor = (VIActor *)index;
    if (actor->stamp != stamp && !(actor->flags & 4)) {
        if (!query.FilterActor(*this, index)) {
            VIActor *seen = (VIActor *)index;
            const VIVect3 &at = seen->location;
            float x = at.x - sphere.c.x;
            float y = at.y - sphere.c.y;
            float z = at.z - sphere.c.z;
            float distance = x * x + y * y + z * z;
            if (distance < sphere.r * sphere.r) {
                if (!clip.CullByTop(seen->bounds)) {
                    ((VIActor *)index)->stamp = stamp;
                    query.actors.Insert(distance, index);
                    if (query.actors.Size() > query.limit)
                        query.actors.Erase(query.actors.Prev(query.actors.End()));
                }
            } else {
                do {} while (0);            // a debug macro that is empty here
                seen->stamp = stamp;
            }
        } else {
            ((VIActor *)index)->stamp = stamp;
        }
    }
    return 0;
}

int VIScene::QueryActorsInVolume(const VIBBox &box, VISceneQuery &query)
{
    VISceneBBoxQueryVars vars;
    vars.pass = 0;
    vars.scene = this;
    vars.box = box;
    vars.query = &query;
    vars.box.Store(vars.corners);
    if (world.QueryVolume(vars) < 0)
        return -1;
    stamp++;
    return 0;
}

int VIScene::QueryIntersection(VIBBox &box, VIActorFilter &filter, VIQueryTriList &list)
{
    VISceneIntersectVars vars;
    vars.box = box;
    vars.scene = this;
    vars.pass = 0;
    vars.filter = &filter;
    vars.collide = collide;
    vars.list = &list;
    box.Store(vars.corners);
    vars.sphere.Init(box);
    if (world.QueryIntersection(vars) < 0)
        return -1;
    stamp++;
    return 0;
}

int VIScene::UpdateActor(ptrint index)
{
    VIActor *actor = (VIActor *)index;
    VIVect3 corners[8];
    VISceneInsertVars vars;
    actor->CalcObjectToWorld();
    int sprite = actor->sprite;
    actor->matrix.Mul(sprites[sprite]->sphere.c, actor->bounds.c);
    actor->bounds.r = sprites[sprite]->sphere.r * actor->scale;
    if (RemoveActor(index) < 0)
        return -1;
    vars.pass = 0;
    vars.actor = actor;
    vars.zone = -1;
    vars.scene = this;
    sprites[sprite]->bounds.Transform(actor->matrix, vars.corners);
    vars.sphere = actor->bounds;
    if (world.InsertActor(vars) < 0)
        return -1;
    stamp++;
    return 0;
}

int VIScene::RemoveActorsFromZone(VIZone &zone, VIArray<ptrint> &removed)
{
    int count = 0;
    int i;
    ptrint occup;
    stamp++;
    for (i = 0; i < zone.Rooms().size; i++) {
        for (occup = zone.Rooms()[i].first; occup != -1; occup = ((VISceneOccup *)occup)->nextInRoom) {
            VIActor *actor = (VIActor *)((VISceneOccup *)occup)->actor;
            if (actor->stamp != stamp) {
                actor->stamp = stamp;
                count++;
            }
        }
    }
    if (removed.Init(count) < 0)
        return -1;
    count = 0;
    for (i = 0; i < zone.Rooms().size; i++) {
        while ((occup = zone.Rooms()[i].first) != -1) {
            if (((VIActor *)((VISceneOccup *)occup)->actor)->stamp == stamp) {
                removed[count] = ((VISceneOccup *)occup)->actor;
                count++;
                RemoveActor(((VISceneOccup *)occup)->actor);
            }
        }
    }
    return 0;
}

int VIScene::ReleaseStatic(VIZone &zone, VILoader &loader)
{
    int i;
    for (i = 0; i < zone.Rooms().size; i++) {
        for (int j = 0; j < zone.Rooms()[i].actors.size; j++) {
            VIActor *actor = (VIActor *)zone.Rooms()[i].actors[j];
            if (actor->transfer != -1) {
                if (loader.Release(actor->transfer, *this) < 0)
                    return -1;
                actor->transfer = -1;
            }
            if (ReleaseActor((ptrint)actor) < 0)
                return -1;
        }
        if (zone.Rooms()[i].statics.Clear() < 0)
            return -1;
        if (zone.Rooms()[i].actors.Clear() < 0)
            return -1;
    }
    for (i = 0; i < zone.Rooms().size; i++) {
        if (zone.Rooms()[i].flags & 4) {
            int palette;
            if (!dictionary->FindTyped(zone.Rooms()[i].paletteID, VIRESOURCE_PALETTE, palette))
                return -1;
            if (raster) {
                raster->ReleaseMaterialPal(palette, *dictionary);
                zone.Rooms()[i].flags &= ~4;
            }
        }
        if (zone.Rooms()[i].paletteTransfer != -1) {
            if (loader.Release(zone.Rooms()[i].paletteTransfer, *this) < 0)
                return -1;
            zone.Rooms()[i].paletteTransfer = -1;
        }
        if (zone.Rooms()[i].spriteTransfer != -1) {
            if (loader.Release(zone.Rooms()[i].spriteTransfer, *this) < 0)
                return -1;
            zone.Rooms()[i].spriteTransfer = -1;
        }
        if (zone.Rooms()[i].tableTransfer != -1) {
            if (loader.Release(zone.Rooms()[i].tableTransfer, *this) < 0)
                return -1;
            zone.Rooms()[i].tableTransfer = -1;
        }
        if (!(zone.Rooms()[i].flags & 2)) {
            if (zone.Rooms()[i].sprite != -1) {
                if (ReleaseSprite(zone.Rooms()[i].sprite) < 0)
                    return -1;
            }
            zone.Rooms()[i].sprite = -1;
            zone.Rooms()[i].flags |= 1;
        }
    }
    return 0;
}

int VIScene::StreamInStaticActor(ptrint index, VIZone &zone, VISceneStreamVars &vars)
{
    VIActor *actor = (VIActor *)index;
    int sprite;
    VIResourceType type;
    if (!vars.dictionary->Find(actor->resource, type, sprite)) {
        if (actor->transfer == -1) {
            actor->transfer = zone.Load(actor->resource, vars.zone, *vars.loader, vars.archive);
            if (actor->transfer < 0)
                return -1;
        }
    } else {
        actor->sprite = sprite;
        if (sprites[sprite]->GetInstType(*this) == 1) {
            actor->sprite = sprites[sprite]->Copy(*this, raster, sound, *collide, 0);
            sprites[actor->sprite]->shared = sprite;
            ++sprites[sprite]->users;
        }
        ++sprites[actor->sprite]->users;
        if (actor->transfer != -1) {
            if (vars.loader->Release(actor->transfer, *this) < 0)
                return -1;
            actor->transfer = -1;
        }
    }
    return 0;
}

int VIScene::StreamOutStaticActor(ptrint index, VISceneStreamVars &vars)
{
    VIActor *actor = (VIActor *)index;
    if (actor->transfer != -1) {
        if (vars.loader->Release(actor->transfer, *this) < 0)
            return -1;
        actor->transfer = -1;
    }
    if (actor->sprite != -1) {
        if (ReleaseSprite(actor->sprite) < 0)
            return -1;
        actor->sprite = -1;
    }
    if (actor->lighting != -1) {
        if (ReleaseStaticLighting(actor->lighting) < 0)
            return -1;
        actor->lighting = -1;
    }
    actor->flags |= 4;
    return UpdateProxyActor(index) < 0 ? -1 : 0;
}

int VIScene::ReplaceProxyRooms(VIZone &zone)
{
    for (int i = 0; i < zone.Rooms().size; i++) {
        if (zone.Rooms()[i].flags & 2) {
            VIResourceType type;
            int sprite;
            if (dictionary->Find(zone.Rooms()[i].spriteID, type, sprite)) {
                if (type != VIRESOURCE_SPRITE)
                    return -1;
                zone.Rooms()[i].sprite = sprite;
                zone.Rooms()[i].flags &= ~2;
            }
        }
    }
    return 0;
}

int VIScene::ReplaceStaticProxyActors(VIZone &zone)
{
    for (int i = 0; i < zone.Rooms().size; i++) {
        for (int j = 0; j < zone.Rooms()[i].actors.size; j++) {
            VIActor *actor = (VIActor *)zone.Rooms()[i].actors[j];
            if (actor->flags & 4) {
                VIResourceType type;
                int sprite;
                if (!dictionary->Find(actor->resource, type, sprite))
                    return -1;
                if (ReplaceProxyActor((ptrint)actor, sprite) < 0)
                    return -1;
            }
        }
    }
    return 0;
}

int VIScene::CreateRefMap(int hold)
{
    VIRefMap *refs = new (operator new(sizeof(VIRefMap))) VIRefMap;
    if (!refs)
        return -1;
    int index = refMaps.Add(refs);
    if (index < 0)
        return -1;
    if (hold)
        refs->users++;
    return index;
}

int VIScene::QueryVolumeActor(ptrint index, VIBBox &box, VISceneQuery &query)
{
    VIActor *actor = (VIActor *)index;
    if (actor->stamp != stamp && !(actor->flags & 4)) {
        actor->stamp = stamp;
        if (box.Contains(actor->location)) {
            if (!query.FilterActor(*this, index)) {
                if (query.found.Add(index) < 0)
                    return -1;
            }
        }
    }
    return 0;
}

int VIScene::QueryIntersectionActor(ptrint index, VIBBox &box, VIActorFilter &filter, VIQueryTriList &list)
{
    VIActor *actor = (VIActor *)index;
    if (actor->stamp != stamp && !(actor->flags & 4)) {
        actor->stamp = stamp;
        if (!filter.FilterActor(*this, index)) {
            int sprite = actor->sprite;
            if (!box.CullIntersect(actor->bounds))
                return sprites[sprite]->QueryIntersection(box, list, actor->matrix, *this);
        }
    }
    return 0;
}
