// VIWalkCamera orbit distance.
#include "../ptrint.h"
#include "viwalkcamera.h"

int VIWalkCamera::SetOrbitDistance(float distance)
{
    float d = GREATER(distance, nearestDistance);
    d = LESSER(d, farthestDistance);
    last.distanceForce = 0.0f;
    next.distance = d;
    next.distanceSpeed = 0.0f;
    last.distanceSpeed = 0.0f;
    next.distanceForce = 0.0f;
    last.distance = d;
    return 0;
}
