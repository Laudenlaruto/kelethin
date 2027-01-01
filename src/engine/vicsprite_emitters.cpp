// VICSprite::UpdateParticleEmitters: the emitters go with the nodes of the body.
#define VIMATRIX44_CTOR
#define VIARRAY_SIZE
#include "vicsprite.h"
#include "viscene.h"
#include "vicamera.h"
#include "viraster_class.h"

class VIRaster;

inline float DistanceSquared(const VIVect3 &a, const VIVect3 &b)
{
    float x = a.x - b.x;
    float y = a.y - b.y;
    float z = a.z - b.z;
    return x * x + y * y + z * z;
}

int VICSprite::UpdateParticleEmitters(VICamera &camera, VIScene &scene, VIRaster &raster, VIMatrix44 &modelView)
{
    VIMatrix44 centered;
    VIMatrix44 place;
    VIVect3 at;
    if (scene.GetTime() != emitterTime) {
        emitterTime = scene.GetTime();
        place.Mul(modelView, camera.viewToWorld);
        CalcTransAboutCenter(place, scene, centered);
        for (int i = 0; i < emitters.Size(); i++) {
            if ((emitters[i].flags & 1) && !(flags & 4))
                continue;
            place.Mul(nodes[emitters[i].node].place, centered);
            at.Set(place.row[3].x, place.row[3].y, place.row[3].z);
            if (DistanceSquared(at, camera.location) > 10000.0f) {
                emitters[i].emitter.Purge();
            } else {
                if (emitters[i].inWorld)
                    emitters[i].emitter.SetLocation(at);
                else
                    emitters[i].emitter.SetLocation(VIVect3(0.0f, 0.0f, 0.0f));
                if (emitters[i].inWorld) {
                    VIMatrix33 direction;
                    direction.row[0][0] = place.row[0][0];
                    direction.row[0][1] = place.row[0][1];
                    direction.row[0][2] = place.row[0][2];
                    direction.row[1][0] = place.row[1][0];
                    direction.row[1][1] = place.row[1][1];
                    direction.row[1][2] = place.row[1][2];
                    direction.row[2][0] = place.row[2][0];
                    direction.row[2][1] = place.row[2][1];
                    direction.row[2][2] = place.row[2][2];
                    emitters[i].emitter.SetDirection(direction);
                } else {
                    emitters[i].emitter.SetDirection(VIVect3(0.0f, 0.0f, 1.0f));
                    emitters[i].emitter.SetSpace(place);
                }
                if (emitters[i].bound != 1 || emitters[i].started + emitters[i].duration >= scene.GetTime())
                    emitters[i].emitter.Update();
            }
        }
    }
    return 0;
}
