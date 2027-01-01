// map::readMap (main/map), on its own.
#include "map.h"

// Takes the seen parts of the map from the save: every second tile of every second row, two of them to a byte. Those between are the mean of their
// neighbours, and the last tile of a row and the last row are like the one before.
void map::readMap(unsigned char *in)
{
    for (int i = 0; i < 216; i += 2) {
        for (int j = 0; j < 216; j += 4) {
            maptiles[i][j].seen = *in >> 4;
            maptiles[i][j + 2].seen = *in & 0xF;
            in++;
        }
    }
    for (int i = 0; i < 216; i += 2) {
        for (int j = 0; j < 214; j += 2)
            maptiles[i][j + 1].seen = (maptiles[i][j].seen + maptiles[i][j + 2].seen + 1) >> 1;
        maptiles[i][215].seen = maptiles[i][214].seen;
    }
    for (int j = 0; j < 216; j++) {
        for (int i = 0; i < 214; i += 2)
            maptiles[i + 1][j].seen = (maptiles[i][j].seen + maptiles[i + 2][j].seen + 1) >> 1;
        maptiles[215][j].seen = maptiles[214][j].seen;
    }
}
