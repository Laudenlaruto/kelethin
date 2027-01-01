// VIWalkControl::Walk: a step.
#include "../ptrint.h"
#include "viwalkcontrol.h"

int VIWalkControl::Walk(float x, float y)
{
    VIVect3 step;
    VIVect3 unused;
    if ((now.state & WALK_ONFLOOR) || (now.state & WALK_BLOCKED) || (now.state & WALK_UNDER) || (now.state & WALK_SURFACE)) {
        step.Set(LESSER(GREATER(x, -1.0f), 1.0f), LESSER(GREATER(y, -1.0f), 1.0f), 0.0f);
        if (step.Magnitude() > 1.0f)
            step.Normalize();
        if (!((now.state & WALK_UNDER) || (now.state & WALK_SURFACE)))
            now.force.AddScaled(forward, walkForce * step.x);
        else
            now.force.AddScaled(look, walkForce * step.x);
        now.force.AddScaled(side, walkForce * step.y);
    }
    return 0;
}
