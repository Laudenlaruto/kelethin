// VICamera::Update.
#define VIMATRIX44_CTOR
#include "vimath.h"
#include "vifrustum.h"
#include "vicamera.h"

extern "C" void sceVu0CopyMatrix(VIMatrix44 *to, const VIMatrix44 *from);

int VICamera::Update(const VIVect3 &at, VIVect3 &x, VIVect3 &y, VIVect3 &z, VIMatrix44 &projection)
{
    VIMatrix44 inverse;
    frustum.Init();
    location = at;
    worldToView.row[0][0] = x[0];
    worldToView.row[0][1] = y[0];
    worldToView.row[0][2] = z[0];
    worldToView.row[0][3] = 0.0f;
    worldToView.row[1][0] = x[1];
    worldToView.row[1][1] = y[1];
    worldToView.row[1][2] = z[1];
    worldToView.row[1][3] = 0.0f;
    worldToView.row[2][0] = x[2];
    worldToView.row[2][1] = y[2];
    worldToView.row[2][2] = z[2];
    worldToView.row[2][3] = 0.0f;
    worldToView.row[3][0] = -at[0] * worldToView.row[0][0] + -at[1] * worldToView.row[1][0] + -at[2] * worldToView.row[2][0];
    worldToView.row[3][1] = -at[0] * worldToView.row[0][1] + -at[1] * worldToView.row[1][1] + -at[2] * worldToView.row[2][1];
    worldToView.row[3][2] = -at[0] * worldToView.row[0][2] + -at[1] * worldToView.row[1][2] + -at[2] * worldToView.row[2][2];
    worldToView.row[3][3] = 1.0f;
    viewToWorld.row[0][0] = x[0];
    viewToWorld.row[0][1] = x[1];
    viewToWorld.row[0][2] = x[2];
    viewToWorld.row[0][3] = 0.0f;
    viewToWorld.row[1][0] = y[0];
    viewToWorld.row[1][1] = y[1];
    viewToWorld.row[1][2] = y[2];
    viewToWorld.row[1][3] = 0.0f;
    viewToWorld.row[2][0] = z[0];
    viewToWorld.row[2][1] = z[1];
    viewToWorld.row[2][2] = z[2];
    viewToWorld.row[2][3] = 0.0f;
    viewToWorld.row[3][0] = at[0];
    viewToWorld.row[3][1] = at[1];
    viewToWorld.row[3][2] = at[2];
    viewToWorld.row[3][3] = 1.0f;
    sceVu0CopyMatrix(&viewToClip, &projection);
    worldToClip.Mul(worldToView, viewToClip);
    inverse.Invert(viewToClip);
    CalcFrustum(inverse, viewToWorld);
    return 0;
}
