// VISprite::QueryEmitters: a sprite that is itself of the kind that is asked for.
#define VIMATRIX44_CTOR
#define VIMATRIX44_COPY
#include "visprite.h"
#include "viscenequery.h"

extern "C" void sceVu0CopyMatrix(VIMatrix44 *to, const VIMatrix44 *from);

class VIScene;

int VISprite::QueryEmitters(VIScene &scene, const VIMatrix44 &world, VIEmitterQuery &query)
{
    float key;
    VIVect3 at;
    VIEmitterEntry entry;
    if (query.type == type) {
        at[0] = world.row[3].x;
        at[1] = world.row[3].y;
        at[2] = world.row[3].z;
        float inverse = 1.0f / sqrtf(at[0] * at[0] + at[1] * at[1] + at[2] * at[2]);
        key = sphere.r * sqrtf(world.row[0].x * world.row[0].x + world.row[0].y * world.row[0].y + world.row[0].z * world.row[0].z) * inverse;
        entry.actor = query.actor;
        entry.sprite = query.sprite;
        sceVu0CopyMatrix(&entry.world, &world);
        query.entries.Insert(key, entry);
        if (query.entries.Size() > query.limit)
            query.entries.Erase(query.entries.Begin());
    }
    return 0;
}
