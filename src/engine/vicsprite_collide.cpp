// VICSprite: running into it, and how loud and from which side it is heard.
#include "vicsprite.h"
#include "vicamera.h"

int VICSprite::CalcVolumeAndPan(VICamera &camera, const VIVect3 &at, float &volume, float &pan)
{
    VIVect3 away;
    VIVect3 right;
    const VIVect3 &ear = camera.location;
    float loud = 1.0f - ear.Distance(at) * 0.02f;
    loud = loud > 0.0f ? loud : 0.0f;
    loud = loud < 1.0f ? loud : 1.0f;
    volume = loud;
    if (loud > 0.0f) {
        const VIVect3 &direction = camera.direction;
        away.x = ear.x - at.x;
        away.y = 0.0f;
        away.z = ear.z - at.z;
        right.x = direction.z;
        right.y = 0.0f;
        right.z = -direction.x;
        away.Normalize();
        right.Normalize();
        pan = away.x * right.x + away.z * right.z;
    } else {
        pan = 0.0f;
    }
    return 0;
}

int VICSprite::Collide(VICollSphere &sphere, VISceneFilter &filter, VIScene &scene, VICollide &collide)
{
    if (dead)
        return 0;
    return collide.CollideObj(sphere, capsule);
}
