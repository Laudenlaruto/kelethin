#include "../ptrint.h"
#include "viworld.h"
#include "viclipstack.h"

int VIWorld::RenderByFrustum(VISceneRendVars &vars)
{
    vars.depth = 1;
    vars.world = this;
    if (IsEmpty())
        return 0;
    if (vars.clip->PushFrustum(*vars.camera) < 0)
        return -1;
    vars.clip->GetTop(vars.numCorners, &vars.corners, vars.numPlanes, &vars.planes);
    if (RenderByVolume(vars) < 0)
        return -1;
    return vars.clip->Pop() < 0 ? -1 : 0;
}

int VIWorld::CalcTerrainProfile(const VIVect3 &pos) const
{
    int row, col;
    CalcTerrainCell(pos, row, col);
    int index = row * columns * cells + col;
    return regions[index].kind;
}

int VIWorld::CalcTerrainCell(const VIVect3 &pos, int &row, int &col) const
{
    float width = size;
    float scale = (float)cells / width;
    VIVect3 rel = pos - origin;
    float half = width * 0.5f;
    rel[0] += half;
    rel[2] += half;
    row = (int)(rel[2] * scale);
    col = (int)(rel[0] * scale);
    row = LESSER(GREATER(row, 0), (rows * cells - 1));
    col = LESSER(GREATER(col, 0), (columns * cells - 1));
    return 0;
}

int VIWorld::CalcTerrainCellBVolume(int row, int col, VIBBox &box) const
{
    float size = this->size / (float)cells;
    box.min[0] = col * size;
    box.min[1] = bounds.min[1];
    box.min[2] = row * size;
    box.max[0] = (col + 1) * size;
    box.max[1] = bounds.max[1];
    box.max[2] = (row + 1) * size;
    if (zones.size == 1) {
        const VIVect3 &at = origin;
        VIVect3 offset(-at.x, -at.y, -at.z);
        box.min += offset;
        box.max += offset;
    }
    return 0;
}
