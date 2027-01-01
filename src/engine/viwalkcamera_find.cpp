// VIWalkCamera: a way round what stands between the camera and the one it follows.
#include "viwalkcamera.h"
#include "viwalkcollide.h"

extern "C" float fmodf(float number, float divisor);

#define PI 3.1415926f

// The first of eight directions where nothing is in the way. 0: there is none.
int VIWalkCamera::FindOrbitAngle(float angle, VIScene &scene, float &found)
{
    int i;
    VIVect3 from;
    VIVect3 to;
    VIVect3 direction;
    float angles[8];
    VICollSphere sphere;
    VIWalkCameraFilter filter;
    angles[0] = angle;
    angles[1] = fmodf(angle + PI / 4.0f, 2.0f * PI);
    angles[2] = fmodf(angle - PI / 4.0f, 2.0f * PI);
    angles[3] = fmodf(angle + PI / 2.0f, 2.0f * PI);
    angles[4] = fmodf(angle - PI / 2.0f, 2.0f * PI);
    angles[5] = fmodf(angle + 3.0f * PI / 4.0f, 2.0f * PI);
    angles[6] = fmodf(angle - 3.0f * PI / 4.0f, 2.0f * PI);
    angles[7] = fmodf(angle + PI, 2.0f * PI);
    found = angles[0];
    for (i = 0; i < 8; i++) {
        from = before.location;
        from[1] += eyeHeight;
        direction.HPR(angles[i], -last.orbit[1], 0.0f);
        to = before.location;
        to[1] += eyeHeight;
        to.AddScaled(direction, last.distance);
        from[1] += before.lift;
        to[1] += before.lift;
        if (sphere.Init(from, to, cameraRadius) < 0)
            return -1;
        filter.Init(sceneMask);
        if (!scene.Collide(sphere, filter)) {
            found = angles[i];
            break;
        }
    }
    return i != 8;
}

// The first of eight directions where nothing is in the way, or the one where it is the farthest away.
int VIWalkCamera::FindBestOrbitAngle(float angle, VIScene &scene, float &found)
{
    VIVect3 from;
    VIVect3 to;
    VIVect3 direction;
    float angles[8];
    int best = -1;
    float farthest = 0.0f;
    int i;
    VICollSphere sphere;
    VIWalkCameraFilter filter;
    angles[0] = angle;
    angles[1] = fmodf(angle + PI / 4.0f, 2.0f * PI);
    angles[2] = fmodf(angle - PI / 4.0f, 2.0f * PI);
    angles[3] = fmodf(angle + PI / 2.0f, 2.0f * PI);
    angles[4] = fmodf(angle - PI / 2.0f, 2.0f * PI);
    angles[5] = fmodf(angle + 3.0f * PI / 4.0f, 2.0f * PI);
    angles[6] = fmodf(angle - 3.0f * PI / 4.0f, 2.0f * PI);
    angles[7] = fmodf(angle + PI, 2.0f * PI);
    for (i = 0; i < 8; i++) {
        from = before.location;
        from[1] += eyeHeight;
        direction.HPR(angles[i], -last.orbit[1], 0.0f);
        to = before.location;
        to[1] += eyeHeight;
        to.AddScaled(direction, last.distance);
        from[1] += before.lift;
        to[1] += before.lift;
        if (sphere.Init(from, to, cameraRadius) < 0)
            return -1;
        filter.Init(sceneMask);
        if (!scene.Collide(sphere, filter)) {
            best = i;
            break;
        }
        if (best == -1 || sphere.GetHitDistance() > farthest) {
            farthest = sphere.GetHitDistance();
            best = i;
        }
    }
    found = angles[best];
    return 0;
}
