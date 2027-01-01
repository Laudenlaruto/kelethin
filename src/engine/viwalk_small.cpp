// VIWalkCamera and VIWalkControl: walking about.
#include "viwalkcamera.h"

extern "C" float fmodf(float x, float y);

int VIWalkCamera::ChooseOrbitAngle(float angle, VIScene &scene)
{
    float best;
    angle = fmodf(angle, 2.0f * 3.1415926f);
    FindBestOrbitAngle(angle, scene, best);
    SetOrbitAngle(best);
    return 0;
}

VIVect3 VIWalkControl::Gravity(0.0f, -19.6f, 0.0f);
VIVect3 VIWalkControl::WGravity(0.0f, -1.0f, 0.0f);

int VIWalkControl::Move(float x, float y)
{
    VIVect2 stick(x, y);
    float size = stick.Magnitude();
    if (size > walkFrom) {
        stick.Normalize();
        if (size > runFrom)
            Run(stick.x, stick.y);
        else
            Walk(stick.x, stick.y);
    }
    return 0;
}

int VIWalkControl::Init(const VIVect3 &location, const VIVect3 &direction, VIScene &scene)
{
    InitParms();
    before.state = 1;
    now.state = 1;
    SetLocation(location, direction, scene);
    return 0;
}
