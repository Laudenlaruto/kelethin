// VICamera::CalcFrustum: the corners of what the camera sees.
#define VIVECT4_PROJECT
#include "vimath.h"
#include "vifrustum.h"
#include "vicamera.h"

VIVect4 operator*(const VIVect4 &v, const VIMatrix44 &m);

int VICamera::CalcFrustum(const VIMatrix44 &fromScreen, const VIMatrix44 &toWorld)
{
    VIVect4 corner;

    corner.Set(-1.0f, 1.0f, -1.0f, 1.0f);
    corner = corner * fromScreen;
    corner *= 1.0f / corner[3];
    toWorld.Mul(corner, frustum.vertex[0]);

    corner.Set(1.0f, 1.0f, -1.0f, 1.0f);
    corner = corner * fromScreen;
    corner *= 1.0f / corner[3];
    toWorld.Mul(corner, frustum.vertex[1]);

    corner.Set(1.0f, -1.0f, -1.0f, 1.0f);
    corner = corner * fromScreen;
    corner *= 1.0f / corner[3];
    toWorld.Mul(corner, frustum.vertex[2]);

    corner.Set(-1.0f, -1.0f, -1.0f, 1.0f);
    corner = corner * fromScreen;
    corner *= 1.0f / corner[3];
    toWorld.Mul(corner, frustum.vertex[3]);

    corner.Set(-1.0f, 1.0f, 1.0f, 1.0f);
    corner = corner * fromScreen;
    corner *= 1.0f / corner[3];
    toWorld.Mul(corner, frustum.vertex[4]);

    corner.Set(1.0f, 1.0f, 1.0f, 1.0f);
    corner = corner * fromScreen;
    corner *= 1.0f / corner[3];
    toWorld.Mul(corner, frustum.vertex[5]);

    corner.Set(1.0f, -1.0f, 1.0f, 1.0f);
    corner = corner * fromScreen;
    corner *= 1.0f / corner[3];
    toWorld.Mul(corner, frustum.vertex[6]);

    corner.Set(-1.0f, -1.0f, 1.0f, 1.0f);
    corner = corner * fromScreen;
    corner *= 1.0f / corner[3];
    toWorld.Mul(corner, frustum.vertex[7]);

    frustum.CalcPlanes();
    return 0;
}
