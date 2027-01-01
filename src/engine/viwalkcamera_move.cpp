// VIWalkCamera::MoveCamera: takes the camera round what is between it and the one it follows.
#include "viwalkcamera.h"
#include "viwalkcollide.h"

static inline void SubtractScaled(VIVect3 &v, const VIVect3 &w, float s) { v.x -= w.x * s; v.y -= w.y * s; v.z -= w.z * s; }

int VIWalkCamera::MoveCamera(VIScene &scene)
{
    VICollSphere sphere;
    VIWalkCameraFilter filter;
    VIVect3 from;
    VIVect3 to;
    VIVect3 direction;

    if (mode == VIWALKCAMERA_3) {
        if (!((next.flags & 1) || (next.flags & 4) || (next.flags & 8))) {
            from = now.location;
            from[1] += eyeHeight;
            direction.HPR(next.orbit[0], -orbitPitch, 0.0f);
            to = now.location;
            to[1] += eyeHeight;
            to.AddScaled(direction, next.distance);
            from[1] += now.lift;
            to[1] += now.lift;
            if (sphere.Init(from, to, cameraRadius) < 0)
                return -1;
            filter.Init(sceneMask);
            if (!scene.Collide(sphere, filter)) {
                if (next.orbit[1] != orbitPitch) {
                    next.newPitch = orbitPitch;
                    next.flags |= 8;
                }
            } else if (next.distance > nearest) {
                next.flags |= 4;
            } else {
                from = now.location;
                from[1] += eyeHeight;
                direction.HPR(next.orbit[0], -highPitch, 0.0f);
                to = now.location;
                to[1] += eyeHeight;
                to.AddScaled(direction, next.distance);
                from[1] += now.lift;
                to[1] += now.lift;
                if (sphere.Init(from, to, cameraRadius) < 0)
                    return -1;
                if (!scene.Collide(sphere, filter) && now.floorNormal.y < 0.9f) {
                    if (next.orbit[1] != highPitch) {
                        next.newPitch = highPitch;
                        next.flags |= 8;
                    }
                } else if (!FindOrbitAngle(next.orbit[0], scene, next.newAngle)) {
                    next.flags |= 2;
                } else if (next.orbit[0] != next.newAngle) {
                    next.flags |= 1;
                    now.state |= 0x200;
                }
            }
        }
        direction.HPR(next.orbit[0], -next.orbit[1], 0.0f);
        next.location = now.location;
        next.location[1] += eyeHeight;
        next.location.AddScaled(direction, next.distance);
        next.location[1] += now.lift;
    } else {
        if (mode == VIWALKCAMERA_2) {
            from = now.location;
            from[1] += eyeHeight;
            direction.HPR(now.angles[0], now.angles[1], 0.0f);
            to = now.location;
            to[1] += eyeHeight;
            SubtractScaled(to, direction, next.distance);
        } else {
            from = now.location;
            from[1] += eyeHeight;
            direction.HPR(next.orbit[0], -next.orbit[1], 0.0f);
            to = now.location;
            to[1] += eyeHeight;
            to.AddScaled(direction, next.distance);
        }
        from[1] += now.lift;
        to[1] += now.lift;
        if (collides) {
            if (sphere.Init(from, to, cameraRadius) < 0)
                return -1;
            filter.Init(sceneMask);
            scene.Collide(sphere, filter);
            next.location = sphere.GetHitPoint();
        } else {
            next.location = to;
        }
    }
    return 0;
}
