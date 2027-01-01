// lightSetupForWorld (main/Light), on its own.
#include "light.h"
#include "vec.h"

extern "C" int sprintf(char *, const char *, ...);
void fontPrint(int x, int y, char *text, int color);

inline float distanceSq(const Point3 &a, const Point3 &b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

// Retail has an object of 16 bytes below found[] and nothing uses it, as in runObjectsTask: a block that never runs, with a text of that size.
static const int debugLights = 0;

// Puts the four lights nearest to a piece of the world into the packet, turned the way the piece is: those with a place from the front, those that only
// have a direction from the back. Returns 0 when there is none.
int lightSetupForWorld(Packet *pkt, PolysetHeader *hdr)
{
    if (debugLights) {
        char text[16];
        sprintf(text, "%d", saveValid);
        fontPrint(0, 0, text, 0);
    }
    Light *found[32];
    Box box = hdr->box;
    findLightsInBox_forWorld(box, found, 32);
    int first = 0x1000001F;
    int second = 0x1000001F;
    int third = 0x1000001F;
    int fourth = 0x1000001F;
    found[31] = 0;
    int i = 0;
    if (found[0]) {
        Point3 mid((hdr->box.min.x + hdr->box.max.x) * 0.5f, (hdr->box.min.y + hdr->box.max.y) * 0.5f, (hdr->box.min.z + hdr->box.max.z) * 0.5f);
        for (; found[i]; i++) {
            Light *l = found[i];
            int rank = (int)distanceSq(mid, *(Point3 *)&l->x) << 7 | i;
            int more = first < rank ? rank : first;
            first = first < rank ? first : rank;
            int last = second < more ? more : second;
            second = second < more ? second : more;
            int end = third < last ? last : third;
            third = third < last ? third : last;
            fourth = fourth < end ? fourth : end;
        }
    }
    Light *best[4];
    best[0] = found[first & 0x1F];
    best[1] = found[second & 0x1F];
    best[2] = found[third & 0x1F];
    best[3] = found[fourth & 0x1F];
    unsigned *p = pkt->cur;
    *p++ = 0x6D048000;
    p[8] = 0x1400000E;
    p[9] = 0x6C06C000;
    p[34] = 0x14000004;
    pkt->cur = p + 35;
    short *color = (short *)p;
    float *row = (float *)(p + 10);
    int lo = 0;
    int hi = 3;
    for (i = 0; i < 4; i++) {
        Light *l = best[i];
        if (!l)
            break;
        int at;
        if (l->worldDirW >= 1.0f)
            at = hi--;
        else
            at = lo++;
        color[at * 4 + 0] = l->worldCol[0];
        color[at * 4 + 1] = l->worldCol[1];
        color[at * 4 + 2] = l->worldCol[2];
        color[at * 4 + 3] = l->worldCol[3];
        row[at] = l->worldDirW;
        if (hdr->lightFlags & 1) {
            float *pos = &l->x;
            int swap = ((unsigned)hdr->dirFlags >> 18) & 1;
            float a = pos[swap] * 0.25f;
            float b = pos[swap ^ 1] * 0.25f;
            if (hdr->dirFlags & 0x10000)
                row[at + 4] = -a;
            else
                row[at + 4] = a;
            if (hdr->dirFlags & 0x20000)
                row[at + 8] = -b;
            else
                row[at + 8] = b;
        } else {
            float c = hdr->yaw * 0.00003051851f;
            float s = hdr->pitch * 0.00003051851f;
            row[at + 4] = (c * l->x + s * l->y) * 0.25f;
            row[at + 8] = (-s * l->x + c * l->y) * 0.25f;
        }
        row[at + 12] = l->z * 0.25f;
        row[at + 16] = l->worldRadius * l->worldRadius * 0.0625f;
        row[at + 20] = -l->worldDirZ * 16.0f;
    }
    for (i = lo; i <= hi; i++) {
        color[i * 4 + 0] = 0;
        color[i * 4 + 1] = 0;
        color[i * 4 + 2] = 0;
        color[i * 4 + 3] = 0;
        row[i] = 1.0f;
        row[i + 4] = 0.0f;
        row[i + 8] = 0.0f;
        row[i + 12] = 0.0f;
        row[i + 16] = 0.0f;
        row[i + 20] = 0.0f;
    }
    if (lo == 0 && hi == 3)
        return 0;
    return 1;
}
