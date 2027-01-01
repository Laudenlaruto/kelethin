// Small accessors of srs/VIWalkControl.

#define VIWALKCONTROL_BITS
#include "viwalkcontrol.h"

VIWalkControl::~VIWalkControl()
{
}

int VIWalkControl::ClearForces()
{
    now.force.Set(0.0f, 0.0f, 0.0f);
    now.turnForce.Set(0.0f, 0.0f, 0.0f);
    return 0;
}

int VIWalkControl::IsUnderLiquid()
{
    if (now.state & 0x854) {
        if (!(now.state & 0x10A8)) {
            return 1;
        }
    }
    return 0;
}

int VIWalkControl::IsUnderWater()
{
    return now.in.water && !now.in.waterSurface;
}

int VIWalkControl::IsAtLiquidSurface()
{
    return (now.state & 0x10A8) != 0;
}

int VIWalkControl::IsInLava()
{
    return now.in.lava || now.in.lavaSurface;
}

int VIWalkControl::IsInSlime()
{
    return now.in.slime || now.in.slimeSurface;
}

int VIWalkControl::IsInMud()
{
    return now.in.mud || now.in.mudSurface;
}
