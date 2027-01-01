// VIWalkCamera: the angle it looks from.
#include "viwalkcamera.h"

extern "C" float fmodf(float x, float y);

int VIWalkCamera::SetOrbitAngle(float angle)
{
    next.orbit[0] = fmodf(angle, 6.2831853f);
    last.orbit[0] = fmodf(angle, 6.2831853f);
    if (mode == VIWALKCAMERA_3) {
        VIVect3 direction;
        VIVect3 at;
        direction.HPR(next.orbit[0], -next.orbit[1], 0.0f);
        at = now.location;
        at[1] += eyeHeight;
        at.AddScaled(direction, next.distance);
        at[1] += now.lift;
        last.location = at;
        next.location = at;
    }
    return 0;
}
