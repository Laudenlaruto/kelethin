// One step of the waves of a water patch: the only routine of the game that was written in the PS2's assembly (waterStep at 0x187798), here in C++.
#include <cstring>

typedef short Row[32];

static short add(int a, int b) { return short(a + b > 32767 ? 32767 : a + b < -32768 ? -32768 : a + b); }
static short sub(int a, int b) { return add(a, -b); }

// `height`: 32 rows of 32 points, a row every 80 bytes; `velocity`: a row every 64 bytes; `bits`: 128 words of 16 bits, a column of 16 points each (the highest bit is the first), first for
// the upper half: 1 where there is water. Every point goes towards the middle of its eight neighbours. As in the original a step comes out one row behind: the first one goes to the row
// in front of the field, which is spare, and the last row stays as it is.
extern "C" void waterStep(short *height, short *velocity, char *bits)
{
    Row middle = {}, sum = {}, before = {};     // the row that is worked out: its heights, the sums of three points beside one another, and those of the row above
    for (int row = 0; row < 32; row++) {
        Row next, below;
        memcpy(next, height + row * 40, sizeof next);
        for (int x = 0; x < 32; x++)
            below[x] = add(add(next[x], x < 31 ? next[x + 1] : 0), x ? next[x - 1] : 0);
        short *v = velocity + (row - 1) * 32, *h = height + (row - 1) * 40;
        for (int x = 0; x < 32; x++) {
            unsigned short column;
            memcpy(&column, bits + (row / 16) * 64 + x * 2, 2);
            short pull = sub(add(add(below[x], sum[x]), before[x]), middle[x]);     // the eight neighbours
            pull = short(sub(short(pull >> 3), middle[x]) >> 2);
            short speed = column >> (15 - row % 16) & 1 ? add(v[x], pull) : short(0);
            speed = sub(speed, speed >> 7);
            v[x] = speed;
            h[x] = add(middle[x], speed);
        }
        memcpy(before, sum, sizeof sum), memcpy(sum, below, sizeof sum), memcpy(middle, next, sizeof middle);
    }
}
