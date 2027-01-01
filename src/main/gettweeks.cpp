// getTweeks (unit main/playerSelectionStart): the per-skin offsets of the selection screen model: two angles and a position, taken
// from a table of ten entries built on the stack.
#include "gameobject.h"
#include "net.h"
#include "math3d.h"

struct Tweek {
    short a, b;
    float x, y, z;
    void set(short a_, short b_, float x_, float y_, float z_)
    {
        Tweek v = {a_, b_, x_, y_, z_};
        *this = v;
    }
};

void getTweeks(int i, short *a, short *b, Point3 *out)
{
    Tweek t[10];
    t[0].set(0x3DF, -0x3A7, -18.0f, -6.0f, 3.0f);
    t[1].set(0x29C, -0xFE4, 12.0f, 2.0f, 1.0f);
    t[2].set(0x4AA, 0, -21.0f, -5.0f, 11.0f);
    t[3].set(0, 0, -21.0f, 9.0f, 8.0f);
    t[4].set(0x23A, 0xB0, -29.0f, 3.0f, 0.0f);
    t[5].set(0, 0, -22.0f, 5.0f, 7.0f);
    t[6].set(0, 0, -28.0f, 4.0f, -7.0f);
    t[7].set(0, 0, -24.0f, 4.0f, -1.0f);
    t[8].set(0x2CC, 0x119, -27.0f, 2.0f, 0.0f);
    t[9].set(0, 0, -24.0f, 9.0f, 2.0f);
    *a = t[i].b;
    *b = t[i].a;
    matUntransform34Vec(out, &worldCameraMatrix, (Point3 *)&t[i].x);
}
