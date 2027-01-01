// Unit main/floorGetSaveInfo: the floor sprites (blood, scorch marks) drawn under everything else.
#include "math3d.h"

void *memset(void *, int, __SIZE_TYPE__);
void engineAddTask(void (*task)(), int priority, char *name, int flags);
void floorDraw(void);

#include "floorsprite.h"

extern FloorSprite sprPacket[128];
extern FloorSprite *sprGrid[];
extern ExpandEntry expandList[16];
extern int g_BloodLevel;
float icos(int a);
float isin(int a);
unsigned lightFloorSprite(Point3 pos);
extern char vu1floorstart[];
extern char vu1floorend[];
extern int spriteCount;
extern FloorSprite *fadePacket;
extern FloorSprite *freeList;

// Empties the floor: every sprite goes back on the free list, each with the tag that skips the floor program.
void floorClear(void)
{
    int i;
    spriteCount = 0;
    memset(sprPacket, 0, sizeof(sprPacket));
    for (i = 0; i < 127; i++)
        sprPacket[i].next = &sprPacket[i + 1];
    sprPacket[127].next = 0;
    freeList = sprPacket;
    memset(sprGrid, 0, 900 * sizeof(FloorSprite *));
    int n = (vu1floorend - vu1floorstart + 15) >> 4;
    unsigned val = ((0x4000 - (n << 4)) >> 3) + 2;
    val |= 0x14000000;
    for (i = 0; i < 128; i++)
        sprPacket[i].tag = val;
    fadePacket = 0;
}

void floorAdd(Point3 at, short heading, float size, int kind, int expand);

// Positions and facings are kept times four.
static inline int fix(float f) { return (int)(f * 4.0f); }

// Puts a sprite (a stain of `kind`: 0 blood, otherwise scorch marks) at `at` into its grid cell (30 by 30 cells of 64 units),
// taking a spare packet for the cell when it has none; with `expand` it also joins the list of sprites that keep growing.
void floorAdd(Point3 at, short heading, float size, int kind, int expand)
{
    if (g_BloodLevel == 0 && kind == 0)
        return;
    if (kind == 1)
        return;
    if (kind == 2)
        return;
    int gx = ((int)at.x + 0xF00) >> 8;
    int gy = ((int)at.y + 0xF00) >> 8;
    if (gx < 0 || gx >= 30 || gy < 0 || gy >= 30)
        return;
    FloorSprite *s = sprGrid[gy * 30 + gx];
    if (!s) {
        if (!freeList)
            return;
        s = sprGrid[gy * 30 + gx] = freeList;
        freeList = s->next;
        s->next = 0;
    }
    if (s->count >= 31)
        return;
    int n = s->count;
    int col = lightFloorSprite(at);
    s->e[n].r = col & 0xFF;
    s->e[n].g = (col >> 8) & 0xFF;
    s->e[n].b = (col >> 16) & 0xFF;
    s->e[n].a = 0x80;
    s->e[n].x = fix(at.x);
    s->e[n].y = fix(at.y);
    s->e[n].z = fix(at.z + 3.0f);
    if (kind >= 0 && kind < 3)
        s->e[n].big = 1;
    else
        s->e[n].big = 0;
    s->e[n].cs = fix(icos(heading) * size);
    s->e[n].sn = fix(isin(heading) * size);
    s->e[n].tex = 0x3D3 + kind * 2;
    s->count++;
    s->bigCount += s->e[n].big;
    if (at.z < s->minZ)
        s->minZ = (int)at.z;
    if (at.z > s->maxZ)
        s->maxZ = (int)at.z;
    spriteCount++;
    if (expand) {
        int i;
        for (i = 0; i < 16; i++) {
            if (!expandList[i].target)
                break;
        }
        if (i < 16) {
            expandList[i].target = &s->e[n].cs;
            expandList[i].size = 0.0f;
            expandList[i].full = size;
            expandList[i].heading = heading;
            expandList[i].kind = expand;
        }
    }
}

struct SavedFloor {
    short x, y, z, w, e;
    signed char f;
    char pad;
};

short iatan2(float y, float x);
#include "sqrtf.h"

// Writes every sprite of the floor to `buf` (a count, then a 12-byte record each: position, size, heading, kind) while at
// least 0x100 bytes of `size` remain; returns the bytes written.
int floorGetSaveInfo(char *buf, int size)
{
    char *p = buf;
    char *base = p;
    int *head = (int *)p;
    int count = 0;
    p += 8;
    if (size > 20) {
        for (int k = 0; k < 31; k++) {
            for (int gy = 0; gy < 30; gy++) {
                for (int gx = 0; gx < 30; gx++) {
                    FloorSprite *s = sprGrid[gy * 30 + gx];
                    if (s && k < s->count) {
                        SavedFloor r;
                        r.x = s->e[k].x;
                        r.y = s->e[k].y;
                        r.z = s->e[k].z;
                        r.f = (s->e[k].tex - 0x3D3) >> 1;
                        r.w = (int)(sqrtf(s->e[k].cs * s->e[k].cs + s->e[k].sn * s->e[k].sn) + 0.5f);
                        r.e = iatan2(s->e[k].cs, s->e[k].sn);
                        count++;
                        *(SavedFloor *)p = r;
                        p += sizeof(SavedFloor);
                        if (p - base > size - 256)
                            goto done;
                    }
                }
            }
        }
    }
done:
    *head = count;
    return p - base;
}

// Rebuilds the floor from the saved list at `p` (a count, then 12 bytes each); returns the bytes read.
int floorPutSaveInfo(char *pc)
{
    int *q = (int *)pc;
    int *base = q;
    floorClear();
    int t = q[0];
    q += 2;
    if (t > 0) {
        int n = t;
        do {
            SavedFloor *c = (SavedFloor *)q;
            q += 3;
            n--;
            Point3 v;
            v.x = c->x * 0.25f;
            v.y = c->y * 0.25f;
            v.z = c->z * 0.25f - 3.0f;
            floorAdd(v, c->e, c->w * 0.25f, c->f, 0);
        } while (n);
    }
    return (char *)q - (char *)base;
}

void floorInit(void)
{
    floorClear();
    engineAddTask(floorDraw, 0x1C, "drawFloorSprites (must be before drawworld)", 1);
}
