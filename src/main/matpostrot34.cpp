// matPostRot(Matrix34 *, int, short) (main/evalHermite3D), on its own.
#include "math3d.h"
#include "gameobject.h"

// Turns the matrix by `angle` about its axis 0, 1 or 2 of the world: the columns are mixed, those of the place too.
void matPostRot(Matrix34 *a, int axis, short angle)
{
    float c = icos(angle);
    float s = isin(angle);
    float t;
    switch (axis) {
    case 0:
        t = c * a->m[1] - s * a->m[2];
        a->m[2] = s * a->m[1] + c * a->m[2];
        a->m[1] = t;
        t = c * a->m[4] - s * a->m[5];
        a->m[5] = s * a->m[4] + c * a->m[5];
        a->m[4] = t;
        t = c * a->m[7] - s * a->m[8];
        a->m[8] = s * a->m[7] + c * a->m[8];
        a->m[7] = t;
        t = c * a->m[10] - s * a->m[11];
        a->m[11] = s * a->m[10] + c * a->m[11];
        a->m[10] = t;
        break;
    case 1:
        t = c * a->m[0] + s * a->m[2];
        a->m[2] = -s * a->m[0] + c * a->m[2];
        a->m[0] = t;
        t = c * a->m[3] + s * a->m[5];
        a->m[5] = -s * a->m[3] + c * a->m[5];
        a->m[3] = t;
        t = c * a->m[6] + s * a->m[8];
        a->m[8] = -s * a->m[6] + c * a->m[8];
        a->m[6] = t;
        t = c * a->m[9] + s * a->m[11];
        a->m[11] = -s * a->m[9] + c * a->m[11];
        a->m[9] = t;
        break;
    case 2:
        t = c * a->m[0] - s * a->m[1];
        a->m[1] = s * a->m[0] + c * a->m[1];
        a->m[0] = t;
        t = c * a->m[3] - s * a->m[4];
        a->m[4] = s * a->m[3] + c * a->m[4];
        a->m[3] = t;
        t = c * a->m[6] - s * a->m[7];
        a->m[7] = s * a->m[6] + c * a->m[7];
        a->m[6] = t;
        t = c * a->m[9] - s * a->m[10];
        a->m[10] = s * a->m[9] + c * a->m[10];
        a->m[9] = t;
        break;
    }
}
