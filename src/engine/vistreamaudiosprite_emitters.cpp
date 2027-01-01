// VIStreamAudioSprite::QueryEmitters: the sound that is heard from inside a box, the nearer to its middle the sooner.
#define VIMATRIX44_CTOR
#define VIMATRIX44_COPY
#include "visprite.h"
#include "viscenequery.h"

extern "C" void sceVu0CopyMatrix(VIMatrix44 *to, const VIMatrix44 *from);

int VIStreamAudioSprite::QueryEmitters(VIScene &scene, const VIMatrix44 &world, VIEmitterQuery &query)
{
    if (query.type == type) {
        VIVect3 at;
        VIEmitterEntry entry;
        float key;
        VIMatrix44 inverse;
        inverse.InvertAffine(world);
        at[0] = inverse.row[3][0];
        at[1] = inverse.row[3][1];
        at[2] = inverse.row[3][2];
        if (bounds.Contains(at)) {
            switch (priority) {
            case 0:
                key = 1.0f;
                break;
            case 1:
                key = 2.0f;
                break;
            case 2:
                key = 3.0f;
                break;
            default:
                return -1;
            }
            at[0] -= (bounds.min[0] + bounds.max[0]) * 0.5f;
            at[1] -= (bounds.min[1] + bounds.max[1]) * 0.5f;
            at[2] -= (bounds.min[2] + bounds.max[2]) * 0.5f;
            key -= at.Magnitude() * 0.0001f;
            entry.actor = query.actor;
            entry.sprite = query.sprite;
            sceVu0CopyMatrix(&entry.world, &world);
            query.entries.Insert(key, entry);
            if (query.entries.Size() > query.limit)
                query.entries.Erase(query.entries.Begin());
        }
    }
    return 0;
}
