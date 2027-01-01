// Unit main/deprerotate.
#include "light.h"
#include "swap.h"

extern "C" double floor(double);

// Undoes prerotate: flips and swaps the polyset's position back as dirFlags says, or rotates it back by yaw/pitch
// (the cosine and sine, scaled by 32767) when it is not directional.
void deprerotate(PolysetHeader *ps)
{
    if (ps->lightFlags & 2)
        return;
    if (ps->lightFlags & 1) {
        int flags = ps->dirFlags;
        if (flags & 0x10000)
            ps->x4 = -ps->x4;
        if (flags & 0x20000)
            ps->y4 = -ps->y4;
        if (flags & 0x40000) {
            int y = ps->y4;
            int x = ps->x4;
            ps->y4 = x;
            ps->x4 = y;
        }
    } else {
        float x = ps->x4;
        float y = ps->y4;
        float c = ps->yaw * 3.051850945e-05f;
        float s = ps->pitch * 3.051850945e-05f;
        float nx = x * c - y * s;
        float ny = x * s + y * c;
        ps->x4 = (int)floor(nx + 0.5f);
        ps->y4 = (int)floor(ny + 0.5f);
    }
}

// Applies the polyset's rotation to its position: flips and swaps it as dirFlags says, or rotates it by yaw/pitch
// (the cosine and sine, scaled by 32767) when it is not directional.
void prerotate(PolysetHeader *ps)
{
    if (ps->lightFlags & 2)
        return;
    if (ps->lightFlags & 1) {
        int flags = ps->dirFlags;
        if (flags & 0x40000) {
            int y = ps->y4;
            int x = ps->x4;
            ps->x4 = y;
            ps->y4 = x;
        }
        if (flags & 0x10000)
            ps->x4 = -ps->x4;
        if (flags & 0x20000)
            ps->y4 = -ps->y4;
    } else {
        int ix = ps->x4;
        float x = ix;
        float y = ps->y4;
        float c = ps->yaw * 3.051850945e-05f;
        float s = ps->pitch * 3.051850945e-05f;
        float nx = x * c + y * s;
        float ny = -ix * s + y * c;
        ps->x4 = (int)floor(nx + 0.5f);
        ps->y4 = (int)floor(ny + 0.5f);
    }
}

// Moves the polyset by (x, y, z) quarter units: its position by 16 times that and its bounding box by 4 times.
void translate(PolysetHeader *ps, int x, int y, int z)
{
    float dx = x * 4;
    float dy = y * 4;
    float dz = z * 4;
    ps->x4 += x * 16;
    ps->y4 += y * 16;
    ps->z4 += z * 16;
    ps->box.min.x += dx;
    ps->box.min.y += dy;
    ps->box.min.z += dz;
    ps->box.max.x += dx;
    ps->box.max.y += dy;
    ps->box.max.z += dz;
}

// Puts the corners of the polyset's bounding box in order again (min below max on x and y) after a rotation.
void fixboundbox(PolysetHeader *ps)
{
    if (ps->box.min.x > ps->box.max.x)
        swap(ps->box.min.x, ps->box.max.x);
    if (ps->box.min.y > ps->box.max.y)
        swap(ps->box.min.y, ps->box.max.y);
}

#define WATER_COUNT
#include "waterpolyset.h"
// Turns the water squares of src into dst, rotated a quarter turn per step of rot (0 copies, 1 to 3 rotate), through two
// 32 by 32 byte grids.
void doWatertile(WaterPolysetData *src, WaterPolysetData *dst, int rot)
{
    char in[32][32];
    char out[32][32];
    dst->count = 0;
    for (int y = 0; y < 32; y++) {
        for (int x = 0; x < 16; x++) {
            in[x][y] = (src->top[y] >> (15 - x)) & 1;
            in[x + 16][y] = (src->bottom[y] >> (15 - x)) & 1;
        }
        dst->top[y] = 0;
        dst->bottom[y] = 0;
    }
    switch (rot) {
    case 0:
        for (int j = 0; j < 32; j++)
            for (int k = 0; k < 32; k++)
                out[j][k] = in[j][k];
        break;
    case 1:
        for (int j = 0; j < 32; j++)
            for (int k = 0; k < 32; k++)
                out[31 - k][j] = in[j][k];
        break;
    case 2:
        for (int j = 0; j < 32; j++)
            for (int k = 0; k < 32; k++)
                out[31 - j][31 - k] = in[j][k];
        break;
    case 3:
        for (int j = 0; j < 32; j++)
            for (int k = 0; k < 32; k++)
                out[k][31 - j] = in[j][k];
        break;
    }
    for (int y = 0; y < 32; y++) {
        for (int x = 0; x < 16; x++) {
            if (out[x][y])
                dst->top[y] |= 1 << (15 - x);
            if (out[x + 16][y])
                dst->bottom[y] |= 1 << (15 - x);
        }
    }
}

struct DirBits {
    unsigned low : 16;
    unsigned negx : 1;
    unsigned negz : 1;
    unsigned swapxy : 1;
    unsigned rest : 13;
};

// Turns the polyset a quarter turn per step of rot (1 to 3) inside a tile of cx by cy cells: its position and bounding box
// are swapped and mirrored, and its light direction (dirFlags bits, or yaw and pitch) follows.
void rotate(PolysetHeader *ps, int rot, int cx, int cy)
{
    switch (rot) {
    case 0:
        break;
    case 1:
        swap(ps->x4, ps->y4);
        swap(ps->box.min.x, ps->box.min.y);
        swap(ps->box.max.x, ps->box.max.y);
        ps->x4 = cy * 480 - ps->x4;
        ps->box.min.x = cy * 120 - ps->box.min.x;
        ps->box.max.x = cy * 120 - ps->box.max.x;
        break;
    case 2:
        ps->x4 = cx * 480 - ps->x4;
        ps->box.min.x = cx * 120 - ps->box.min.x;
        ps->box.max.x = cx * 120 - ps->box.max.x;
        ps->y4 = cy * 480 - ps->y4;
        ps->box.min.y = cy * 120 - ps->box.min.y;
        ps->box.max.y = cy * 120 - ps->box.max.y;
        break;
    case 3:
        swap(ps->x4, ps->y4);
        swap(ps->box.min.x, ps->box.min.y);
        swap(ps->box.max.x, ps->box.max.y);
        ps->y4 = cx * 480 - ps->y4;
        ps->box.min.y = cx * 120 - ps->box.min.y;
        ps->box.max.y = cx * 120 - ps->box.max.y;
        break;
    }
    if (ps->lightFlags & 1) {
        int bits = ((DirBits *)&ps->dirFlags)->swapxy + ((DirBits *)&ps->dirFlags)->negx + ((DirBits *)&ps->dirFlags)->negz;
        switch (rot) {
        case 0:
            break;
        case 1: {
            ((DirBits *)&ps->dirFlags)->swapxy = !((DirBits *)&ps->dirFlags)->swapxy;
            int t = ((DirBits *)&ps->dirFlags)->negx;
            ((DirBits *)&ps->dirFlags)->negx = ((DirBits *)&ps->dirFlags)->negz;
            ((DirBits *)&ps->dirFlags)->negz = t;
            if (bits & 1)
                ((DirBits *)&ps->dirFlags)->negx = !((DirBits *)&ps->dirFlags)->negx;
            else
                ((DirBits *)&ps->dirFlags)->negz = !((DirBits *)&ps->dirFlags)->negz;
            break;
        }
        case 2:
            ((DirBits *)&ps->dirFlags)->negx = !((DirBits *)&ps->dirFlags)->negx;
            ((DirBits *)&ps->dirFlags)->negz = !((DirBits *)&ps->dirFlags)->negz;
            break;
        case 3: {
            ((DirBits *)&ps->dirFlags)->swapxy = !((DirBits *)&ps->dirFlags)->swapxy;
            int t = ((DirBits *)&ps->dirFlags)->negx;
            ((DirBits *)&ps->dirFlags)->negx = ((DirBits *)&ps->dirFlags)->negz;
            ((DirBits *)&ps->dirFlags)->negz = t;
            if (bits & 1)
                ((DirBits *)&ps->dirFlags)->negz = !((DirBits *)&ps->dirFlags)->negz;
            else
                ((DirBits *)&ps->dirFlags)->negx = !((DirBits *)&ps->dirFlags)->negx;
            break;
        }
        }
    } else {
        switch (rot) {
        case 0:
            break;
        case 1:
            swap(ps->yaw, ps->pitch);
            ps->yaw *= -1;
            break;
        case 2:
            ps->yaw *= -1;
            ps->pitch *= -1;
            break;
        case 3:
            swap(ps->yaw, ps->pitch);
            ps->pitch *= -1;
            break;
        }
    }
}
