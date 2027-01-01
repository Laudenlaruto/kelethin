// VIRadialFloraSystem::Update: keeps the nine swatches of plants round a place.
#define VIVECT3_COPY
#define OR ||

#define SWATCHES 3              // in each direction
#define CELLS 50                // in a square of the world's grid, from -25
#include "viscene.h"

struct VIRadialFloraSwatch;

// INFERRED (config/inferred.txt): `low` and `high`, set under `if (!single)`. All 337 instructions are right with them, but also with other sources (below).
// With the limits written out 331: only the registers in which spilled values are loaded differ, from 0x30C on: retail is one further in their rotation. Measured by turning it by hand
// under gdb: exactly one step, between `row++` (0x2C8) and the test of `single` (0x30C). One more spilled value was loaded there and not needed in the end.
// Exact are, among others: a check of two or three parts that nobody uses (`single && ...`), two constants set once under a condition (low = -CELLS / 2,
// high = CELLS / 2) and used in the four tests, a start column worked out before the loop, a member stored over itself. Each is as exact with the opposite
// condition or other constants, so retail does not show what stood there. A check with a text of its own did not: the compiler leaves the text
// in the data, and retail has none (0x011D5C80). The beta has the same code, no other build has the function. About 130000 forms tried.
static inline int Differ(const VIVect2I &a, const VIVect2I &b) { return a.x != b.x || a.y != b.y; }

int VIRadialFloraSystem::Update(const VIVect3 &at)
{
    VIRadialFloraSwatch *kept[SWATCHES * SWATCHES];
    VIVect2I shift;
    VIRadialFloraLoc centre;
    VIRadialFloraLoc place;
    int i;
    int row;
    int column;

    int single;
    int low;
    int high;
    if (scene->GetWorldGridNumRows() == 1 OR scene->GetWorldGridNumCols() == 1)
        single = 1;
    else
        single = 0;
    CalcRadialLoc(at, centre);
    if (centre.zone != current.zone || Differ(centre.cell, current.cell) || Differ(centre.grid, current.grid)) {
        for (i = 0; i < SWATCHES * SWATCHES; i++)
            kept[i] = 0;
        shift[0] = current.cell[0] - centre.cell[0];
        shift[1] = current.cell[1] - centre.cell[1];
        shift[0] += (current.grid[0] - centre.grid[0]) * CELLS;
        shift[1] += (current.grid[1] - centre.grid[1]) * CELLS;
        i = 0;
        int first = shift[0] * SWATCHES + shift[1];
        for (row = 0; row < SWATCHES; row++) {
            for (column = 0; column < SWATCHES; column++) {
                if (swatches[i]) {
                    if (row + shift[0] >= 0 && row + shift[0] < SWATCHES && column + shift[1] >= 0 && column + shift[1] < SWATCHES) {
                        kept[first + i] = swatches[i];
                        swatches[i] = 0;
                    } else {
                        ReleaseSwatch(i);
                    }
                }
                i++;
            }
        }
        for (i = 0; i < SWATCHES * SWATCHES; i++)
            swatches[i] = kept[i];
    }

    if (!single) {
        low = -CELLS / 2;
        high = CELLS / 2;
    }
    i = 0;
    place.cell[0] = centre.cell[0] - 1;
    place.grid[0] = centre.grid[0];
    if (!single && place.cell[0] < low) {
        place.grid[0]--;
        place.cell[0] += CELLS;
    }
    for (row = 0; row < SWATCHES; row++) {
        place.cell[1] = centre.cell[1] - 1;
        place.grid[1] = centre.grid[1];
        if (!single && place.cell[1] < low) {
            place.grid[1]--;
            place.cell[1] += CELLS;
        }
        for (column = 0; column < SWATCHES; column++) {
            if (!swatches[i] && place.grid[0] >= 0 && place.grid[0] < scene->GetWorldGridNumRows() &&
                place.grid[1] >= 0 && place.grid[1] < scene->GetWorldGridNumCols()) {
                CalcZoneIndex(place);
                if (CreateSwatch(i, place) < 0)
                    return -1;
            }
            place.cell[1]++;
            if (!single && place.cell[1] >= high) {
                place.grid[1]++;
                place.cell[1] = -CELLS / 2;
            }
            i++;
        }
        place.cell[0]++;
        if (!single && place.cell[0] >= high) {
            place.grid[0]++;
            place.cell[0] = -CELLS / 2;
        }
    }
    current = centre;
    return 0;
}
