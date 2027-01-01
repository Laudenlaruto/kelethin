// map::draw (main/map), on its own.
#define PACKET_BUILDER          // Packet's member functions (light.h)
#define POINT2_DTOR             // creature.h: Point2 goes by reference
#include "../ptrint.h"
#include "map.h"
#include "gameobject.h"
#include "texture.h"
#include "light.h"          // Packet
#include "swap.h"

namespace map {
extern float cursor[3][2];                     // the arrow of a character
extern float iconGeo[4][2];                     // the corners of an icon and their texels (0 or 1)
extern int iconUV[4][2];
extern int mapaccu;                             // time spent in draw, and how often
extern int mapaccucount;
void draw(_worldHeader *world, float x, float y, float scale, float clipX, float clipY, float cursorSize, float iconSize, Point2 at,
          int (*character)(int, Point3 *, short *, int *, int *, int *), short yaw);
}

extern "C" void *memcpy(void *, const void *, __SIZE_TYPE__);
extern "C" double floor(double);
extern "C" double ceil(double);
extern unsigned long long *glistp;
extern unsigned long zwritesOff;
extern int engineScissory1;
extern int engineScissory2;
extern char vu1floorend[];      // the map program starts where the floor program ends
extern char vu1mapend[];
float icos(int a);
float isin(int a);
int scriptStart(char *name);
char scriptGetGameState(char *name);
struct _drawRecord *drawAddToList(void *list, int slot, _texture *tex, struct _drawRecord *rec, int flags);

// min.s and max.s in assembly, as in camera.cpp.
static inline float minF(float a, float b)
{
#ifdef FAYDARK_PC
    return a < b ? a : b;
#else
    float r;
    asm("min.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
    return r;
#endif
}
static inline float maxF(float a, float b)
{
#ifdef FAYDARK_PC
    return a > b ? a : b;
#else
    float r;
    asm("max.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
    return r;
#endif
}
// Integer clamps.
static inline int least(int a, int b) { return a < b ? a : b; }
static inline int most(int a, int b) { return a < b ? b : a; }

static inline unsigned packColor(int r, int g, int b, int a) { return (long)r | ((long)g << 8) | ((long)b << 16) | ((long)a << 24); }
static inline unsigned unpackCode(int addr, int num, int vn, int vl, int usn)
{
    unsigned code = 0x60000000 | addr;
    code |= (num << 16) | (vl << 24);
    code |= (vn << 26) | (usn << 14);
    return code;
}
static inline void setRef(Packet &pk, void *data, int size)
{
    pk.tag = pk.cur;
    *(unsigned long *)pk.tag = ((long)DMA_ADDRESS(data) << 32) | size | 0x30000000; 
}
static inline void setCodes(Packet &pk, unsigned a, unsigned b)
{
    pk.cur[2] = a;
    pk.cur[3] = b;
    pk.cur += 4;
}
// Uploads a VU program so that it ends at the top of the micro memory; returns where it starts.
static inline int loadProgram(Packet &pk, char *start, char *end)
{
    int size = (end - start + 15) >> 4 << 4;
    setRef(pk, start, size >> 4);
    int at = (0x4000 - size) >> 3;
    setCodes(pk, 0, at | 0x4A000000 | ((size >> 3) << 16));
    return at;
}
// A place on the screen, in pixels of 640 by 448 from its middle.
static inline int mapX(float x) { return (int)(x * 32.0f + 32768.0f); }
static inline int mapY(float y) { return (int)(y * 16.0f + 32768.0f); }

// The alpha of an icon: how much of its tile has been seen, at most 128.
static inline int mapAlpha(int seen)
{
    int a = seen << 4;
    if (a >= 128)
        a = 128;
    return a;
}
// Draws the automap, turned with the camera (`yaw`) and centred on `at`, into the rectangle of half size (clipX, clipY) round (x, y): the characters
// (`character` gives their places and colours one after the other, up to -1) as arrows with a shadow, the icons of the level, and the tiles that have been
// seen in strips of 29 columns, each row of them unpacked into the VU's memory.
void map::draw(_worldHeader *world, float x, float y, float scale, float clipX, float clipY, float cursorSize, float iconSize, Point2 at,
               int (*character)(int, Point3 *, short *, int *, int *, int *), short yaw)
{
    if (!willDraw(world, clipX))
        return;
    float mx, my, py, px;
    int i;
    int start = *(volatile int *)DEVICE(0x10000000);     // PC64: the EE's timer 0
    float half = (int)clipX;
    int left = (int)(x - half) + 320;
    int top = (int)y - (int)clipY + 220;
    int right = (int)(x + half) + 320;
    int bottom = (int)y + (int)clipY + 220;
    left = most(0, left);
    top = most(0, top);
    right = least(right, 639);
    bottom = least(bottom, 447);
    Point2 across;
    across.x = icos(-yaw);
    across.y = isin(-yaw);
    Point2 down;
    down.x = -isin(-yaw);
    down.y = icos(-yaw);
    float ax = across.x * 7.5f * scale;
    float ay = across.y * 7.5f * scale;
    float bx = -down.x * 7.5f * scale;
    float by = -down.y * 7.5f * scale;
    float tx = mapOffset[0] + at.x * 0.25f * 0.033333333f;
    float ty = mapOffset[1] + at.y * 0.25f * 0.033333333f;
    float radius = half * 1.333f / scale * 0.13333333f;
    float originX = x - (tx * ax + ty * bx);     // where the map's own (0, 0) lies on the screen
    float originY = y - (tx * ay + ty * by);
    int x0 = (int)floor(maxF(tx - radius - 1.0f, 0.0f));
    int y0 = (int)floor(maxF(ty - radius - 1.0f, 0.0f));
    int x1 = (int)ceil(minF(tx + radius, mapwidth));
    int y1 = (int)ceil(minF(ty + radius, mapheight));
    if (x0 >= x1)
        return;
    if (y0 >= y1)
        return;
    if (scale > 0.125f) {
        Point3 pos;
        short heading;
        int r, g, b;
        Packet pk(glistp);
        pk.openTag();
        pk.put(0x11000000);
        pk.alignDirect();
        pk.openDirect();
        pk.openGif(0, 1);
        pk.setReg(GS_TEXFLUSH, 0);
        pk.setReg(GS_TEX0, 0);
        pk.setReg(GS_TEX1, 0x61);
        pk.setReg(GS_ALPHA, 68);
        pk.setReg(GS_TEST, 0x3001D);
        pk.scissor(left * 2, top, right * 2, bottom);
        int n = 0;
        for (int shown = character(n++, &pos, &heading, &r, &g, &b); shown != -1; shown = character(n++, &pos, &heading, &r, &g, &b)) {
            if (!shown)
                continue;
            Point2 p;
            p.x = pos.x;
            p.y = pos.y;
            worldToMap(&p, &mx, &my);
            px = originX + mx * ax + my * bx;
            py = originY + mx * ay + my * by;
            unsigned short angle = yaw + heading - 0x3FFF;
            Point2 u;
            u.x = icos(angle);
            u.y = isin(angle);
            Point2 v;
            v.x = -u.y;
            v.y = u.x;
            pk.setReg(GS_PRIM, 0x43);
            pk.setColor(0x60000000);
            for (i = 0; i < 3; i++) {
                float gx = scale == 0.0f ? 0.0f : cursor[i][0] * cursorSize;
                float gy = scale == 0.0f ? 0.0f : cursor[i][1] * cursorSize;
                pk.setXY(mapX(px + (gx * u.x + gy * u.y) + 2.0f), mapY(py + (gx * v.x + gy * v.y) + 2.0f));
            }
            pk.setReg(GS_PRIM, 3);
            pk.setColor(packColor(r, g, b, 0x80));
            for (i = 0; i < 3; i++) {
                float gx = scale == 0.0f ? 0.0f : cursor[i][0] * cursorSize;
                float gy = scale == 0.0f ? 0.0f : cursor[i][1] * cursorSize;
                pk.setXY(mapX(px + (gx * u.x + gy * u.y)), mapY(py + (gx * v.x + gy * v.y)));
            }
        }
        pk.scissor(0, engineScissory1, 1279, engineScissory2);
        pk.closeGif();
        pk.closeDirect();
        pk.closeDma();
        void *list = glistp;
        glistp = (unsigned long long *)pk.end();
        drawAddToList(list, 5, 0, 0, 0);
    }
    for (i = 0; i < iconListCount; i++) {
        if (iconList[i].value && !scriptGetGameState(iconList[i].value))
            continue;
        if (iconList[i].script && !scriptStart(iconList[i].script))
            continue;
        Packet pk(glistp);
        pk.openTag();
        pk.put(0x11000000);
        pk.alignDirect();
        pk.openDirect();
        pk.openGif(0, 1);
        pk.setReg(GS_TEXFLUSH, 0);
        pk.setReg(GS_TEX0, 0);
        pk.setReg(GS_TEX1, 0x61);
        pk.setReg(GS_ALPHA, 68);
        pk.setReg(GS_TEST, 0x3001D);
        pk.scissor(left * 2, top, right * 2, bottom);
        pk.setReg(GS_PRIM, 0x154);
        worldToMap(&iconList[i].pos, &mx, &my);
        int iy = (int)my, ix = (int)mx;
        int row = iy < 216 ? iy : 215;
        int column = ix < 216 ? ix : 215;
        row = row < 0 ? 0 : row;
        column = column < 0 ? 0 : column;
        py = originY + mx * ay + my * by;
        px = originX + mx * ax + my * bx;
        pk.setColor(packColor(0x80, 0x80, 0x80, mapAlpha(maptiles[row][column].seen)));
        float size = iconSize * 0.75f;
        for (int j = 0; j < 4; j++) {
            float gx = iconGeo[j][0] * size;
            float gy = iconGeo[j][1] * size;
            _texture *picture = iconList[i].picture;
            if (picture)
                pk.setUV(iconUV[j][0] * picture->width * 16, iconUV[j][1] * picture->height * 16);
            else
                pk.setUV(0, 0);
            if (iconList[i].turns)
                pk.setXY(mapX(px + (gx * across.x + gy * across.y)), mapY(py - (gx * down.x + gy * down.y)));
            else
                pk.setXY(mapX(px + gx), mapY(py + gy));
        }
        pk.scissor(0, engineScissory1, 1279, engineScissory2);
        pk.closeGif();
        pk.closeDirect();
        pk.closeDma();
        void *list = glistp;
        glistp = (unsigned long long *)pk.end();
        drawAddToList(list, 5, iconList[i].picture, 0, 0);
    }
    for (int column = x0; column < x1; column += 29) {
        Packet pk(glistp);
        int width = least(column + 30, x1) - column;
        pk.openTag();
        pk.put(0x11000000);
        pk.alignDirect();
        pk.openDirect();
        pk.openGif(0, 1);
        pk.setReg(GS_TEXFLUSH, 0);
        pk.setReg(GS_TEX0, 0);
        pk.setReg(GS_TEX1, 1);
        pk.setReg(GS_ZBUF, zwritesOff);
        pk.setReg(GS_TEST, 0x3001C);
        pk.setReg(GS_ALPHA, 68);
        pk.setColor(0x80808080);
        pk.setReg(GS_DIMX, 0x1212303012123030L);
        pk.scissor(left * 2, top, right * 2, bottom);
        pk.closeGif();
        pk.closeDirect();
        pk.align();
        pk.closeCnt();
        int program = loadProgram(pk, vu1floorend, vu1mapend);
        pk.openTag();
        pk.put(0x6C0F0000);
        pk.putFloat((originX + column * ax + y0 * bx) * 2.0f + 2048.0f);
        pk.putFloat(originY + column * ay + y0 * by + 2048.0f);
        pk.putFloat(0.0f);
        pk.putFloat(0.0f);
        pk.putFloat(ax * 2.0f);
        pk.putFloat(ay);
        pk.putFloat(0.0f);
        pk.putFloat(0.0f);
        pk.putFloat(bx * 2.0f);
        pk.putFloat(by);
        pk.putFloat(0.0f);
        pk.putFloat(0.0f);
        pk.putFloat(9.9f);
        pk.putFloat(0.0f);
        pk.putFloat(0.0f);
        pk.putFloat(0.0f);
        pk.putFloat(0.0f);
        pk.putFloat(9.9f);
        pk.putFloat(0.0f);
        pk.putFloat(0.0f);
        pk.put((width - 1) | 0x8000);
        pk.put(0xC0AE4000);
        pk.put(0x31531531);
        pk.put(0x5315);
        pk.put(width);
        pk.put(0);
        pk.put(0);
        pk.put(0);
        for (int k = 0; k < 8; k++) {
            int flipX = k & 1;
            int flipY = k & 2;
            int turn = k & 4;
            int corner[4];
            corner[0] = 0;
            corner[1] = 3;
            corner[2] = 6;
            corner[3] = 9;
            if (flipX) {
                swap(corner[0], corner[2]);
                swap(corner[3], corner[1]);
            }
            if (flipY) {
                swap(corner[0], corner[1]);
                swap(corner[2], corner[3]);
            }
            if (turn)
                swap(corner[1], corner[2]);
            pk.put(corner[0]);
            pk.put(corner[1]);
            pk.put(corner[2]);
            pk.put(corner[3]);
        }
        pk.put(program | 0x14000000);
        int buffer = 0x200;
        for (int row = y0; row < y1; row++) {
            pk.put(unpackCode(buffer, width, 1, 2, 1));
            memcpy(pk.cur, &maptiles[row][column], width * 2);
            pk.cur = (unsigned *)((char *)pk.cur + width * 2);
            pk.align();
            pk.put((program + 2) | 0x14000000);
            buffer ^= 0x200;
        }
        pk.align();
        pk.put(0x11000000);
        pk.alignDirect();
        pk.openDirect();
        pk.openGif(0, 1);
        pk.setReg(GS_DIMX, 0x3131757531317575L);
        pk.scissor(0, engineScissory1, 1279, engineScissory2);
        pk.closeGif();
        pk.closeDirect();
        pk.closeDma();
        void *list = glistp;
        glistp = (unsigned long long *)pk.end();
        drawAddToList(list, 5, world->mapTexture, 0, 0);
    }
    mapaccu += *(volatile int *)DEVICE(0x10000000) - start;
    mapaccucount++;
}
