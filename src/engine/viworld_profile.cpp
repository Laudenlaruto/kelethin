// srs/VIWorld: the terrain profile at a grid cell.
#include "viworld.h"

int VIWorld::GetTerrainProfile(int row, int col) const
{
    int numRows = rows * cells;
    int numCols = columns * cells;
    if (row < 0)
        row = 0;
    if (col < 0)
        col = 0;
    if (row > numRows - 1)
        row = numRows - 1;
    if (col > numCols - 1)
        col = numCols - 1;
    return regions[row * columns * cells + col].kind;
}
