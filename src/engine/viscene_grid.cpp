// VIScene: places in the grid of the world, and the times of the day.
#include "viscene.h"

int VIScene::GetWorldGridCenter(int column, int row, VIVect3 &center) const
{
    if (world.rows == 1 && world.columns == 1) {
        center[0] = 0.0f;
        center[1] = 0.0f;
        center[2] = 0.0f;
    } else {
        center[0] = column * world.size;
        center[1] = 0.0f;
        center[2] = row * world.size;
        center += world.origin;
    }
    return 0;
}

int VIScene::CalcWorldLocation(int column, int row, const VIVect3 &offset, VIVect3 &location) const
{
    VIVect3 corner;
    if (world.rows == 1 && world.columns == 1) {
        corner[0] = 0.0f;
        corner[1] = 0.0f;
        corner[2] = 0.0f;
    } else {
        corner[0] = column * world.size;
        corner[1] = 0.0f;
        corner[2] = row * world.size;
    }
    location = corner;
    location += offset;
    return 0;
}

int VIScene::CalcWorldGridOffset(const VIVect3 &location, int &column, int &row, VIVect3 &offset) const
{
    if (world.rows == 1 && world.columns == 1) {
        row = 0;
        column = 0;
        offset = location;
    } else {
        column = (int)(location.x / world.size);
        row = (int)(location.z / world.size);
        offset = location;
        offset[0] -= column * world.size;
        offset[2] -= row * world.size;
        offset -= world.origin;
    }
    return 0;
}

int VIScene::CalcTimeOfDayClipPlanes(VITerrainProfileBlend &blend, float &nearClip, float &farClip)
{
    nearClip = world.profiles[blend.profiles[0]].nearClip * blend.weights[0];
    nearClip += world.profiles[blend.profiles[1]].nearClip * blend.weights[1];
    nearClip += world.profiles[blend.profiles[2]].nearClip * blend.weights[2];
    nearClip += world.profiles[blend.profiles[3]].nearClip * blend.weights[3];
    farClip = world.profiles[blend.profiles[0]].farClip * blend.weights[0];
    farClip += world.profiles[blend.profiles[1]].farClip * blend.weights[1];
    farClip += world.profiles[blend.profiles[2]].farClip * blend.weights[2];
    farClip += world.profiles[blend.profiles[3]].farClip * blend.weights[3];
    return 0;
}
