// VIRadialFloraSystem: from a place in the world to one in its grid, a new swatch there, and the plants of one that are near.
#define VIVECT3_COPY
#define VIARRAY_SIZE
#include "viscene.h"
#include "vifrustum.h"
#include "vicamera.h"

extern "C" float sqrtf(float x);
#ifndef FAYDARK_PC
void *operator new(__SIZE_TYPE__ size) throw();
#endif

#define CELL 40.0f

int VIRadialFloraSystem::DrawSwatch(int index, VICamera &camera)
{
    VIVect3 at;
    VIRadialFloraSwatch *swatch = swatches[index];
    for (int i = 0; i < swatch->plants.Size() && drawCount < 700; i++) {
        const VIVect3 &eye = camera.location;
        VIRadialFloraInst &plant = swatch->plants[i];
        at.x = plant.matrix.row[3].x;
        float x = eye.x - at.x;
        at.y = plant.matrix.row[3].y;
        float y = eye.y - at.y;
        at.z = plant.matrix.row[3].z;
        float z = eye.z - at.z;
        float square = x * x + y * y + z * z;
        if (square < CELL * CELL) {
            if (!camera.frustum.Cull(plant.sphere)) {
                order[drawCount].swatch = index;
                order[drawCount].plant = i;
                order[drawCount].distance = sqrtf(square);
                drawCount++;
            }
        }
    }
    return 0;
}

int VIRadialFloraSystem::CreateSwatch(int index, VIRadialFloraLoc &at)
{
    VIVect3 center;
    VIBBox world;
    VIRadialFloraSwatch *swatch = new VIRadialFloraSwatch;
    if (!swatch)
        return -1;
    swatches[index] = swatch;
    swatch->location = at;
    world = scene->GetWorldBBox();
    scene->GetWorldGridCenter(swatch->location.grid.y, swatch->location.grid.x, center);
    swatch->box.min = center;
    swatch->box.min[0] += swatch->location.cell[1] * CELL;
    swatch->box.min[2] += swatch->location.cell[0] * CELL;
    swatch->box.min[1] = world.min[1];
    swatch->box.max = swatch->box.min;
    swatch->box.max[0] += CELL;
    swatch->box.max[2] += CELL;
    swatch->box.max[1] = world.max[1];
    return CreateFloraInsts(index) < 0 ? -1 : 0;
}

#define MAX(a, b) ((a) < (b) ? (b) : (a))
#define MIN(a, b) ((a) > (b) ? (b) : (a))

// Retail sets a register to 1 at the start (0x010D5708), before CalcWorldGridOffset is called, and compares both
// numbers with it (0x010D57A8, 0x010D57B8). With the 1 written into the tests it is set later, and two floats change places.
int VIRadialFloraSystem::CalcRadialLoc(VIVect3 location, VIRadialFloraLoc &at)
{
    int undivided = 1;          // the rows or columns of a world that is one square
    int row;
    int column;
    VIVect3 offset;
    scene->CalcWorldGridOffset(location, column, row, offset);
    at.grid.x = row;
    at.grid.y = column;
    at.cell[0] = (int)(offset[2] * (1.0f / CELL));
    if (offset[2] < 0.0f)
        at.cell[0]--;
    at.cell[1] = (int)(offset[0] * (1.0f / CELL));
    if (offset[0] < 0.0f)
        at.cell[1]--;
    if (scene->GetWorldGridNumRows() != undivided && scene->GetWorldGridNumCols() != undivided) {
        at.cell[0] = MIN(MAX(at.cell[0], -25), 24);
        at.cell[1] = MIN(MAX(at.cell[1], -25), 24);
    }
    if (column >= 0 && column < scene->GetWorldGridNumCols() && row >= 0 && row < scene->GetWorldGridNumRows())
        CalcZoneIndex(at);
    else
        at.zone = -1;
    return 0;
}
