// floorDraw (unit main/floorGetSaveInfo): draws the floor sprites (blood and other stains), in one packet for VU1.
#define PACKET_BUILDER
#include "../ptrint.h"
#include "prop.h"
#include "texture.h"
#include "world.h"
#include "vec.h"
#include "light.h"
#include "resource.h"

#include "floorsprite.h"

// Positions and facings are kept times four.
static inline int fix(float f) { return (int)(f * 4.0f); }

extern FloorSprite *sprGrid[];
extern ExpandEntry expandList[16];
extern int g_BloodLevel;
extern FloorSprite *fadePacket;
extern int spriteCount;
extern char floorDrawEnable;
extern char vu1floorstart[];
extern char vu1floorend[];
extern unsigned long long *glistp;
extern unsigned long zwritesOff;
extern unsigned long zwritesOn;
int gameIsPaused();
float icos(int a);
float isin(int a);
int worldClipCubeToFrustum(float (*box)[2], int mask);
struct _drawRecord *drawAddToList(void *list, int slot, _texture *tex, struct _drawRecord *rec, int flags);

static inline unsigned unpackCode(int addr, int num, int vn, int vl)
{
    unsigned code = 0x60000000 | addr;
    code |= (num << 16) | (vl << 24);
    code |= vn << 26;
    return code;
}
// Opens a REF tag of `size` quadwords with its first VIF code; the second one follows.
static inline void openRef(Packet &pk, void *data, int size, unsigned code)
{
    pk.openTag();
    *(unsigned long *)pk.tag = ((long)DMA_ADDRESS(data) << 32) | size | 0x30000000; 
    pk.put(code);
}
// Uploads a VU program so that it ends at the top of the micro memory; returns where it starts.
static inline int loadProgram(Packet &pk, char *end, char *start)
{
    int size = (end - start + 15) >> 4 << 4;
    int at = (0x4000 - size) >> 3;
    openRef(pk, start, size >> 4, 0);
    pk.put(at | 0x4A000000 | ((size >> 3) << 16));
    return at;
}
// The lower edge of a cell of the 30x30 grid.
static inline int cellMin(int c) { return (c << 8) - 3840; }
// A part of the grid that is still to be drawn; `mask` = the frustum planes it may cross (0x803F: none, it is inside).
struct FloorArea {
    int mask;
    signed char x0, y0, x1, y1;
};
// The GIF tag of a sprite: a triangle strip of nine registers (RGBAQ, then UV and XYZF2 in turn), the last one in `last`.
static inline void putTag(Packet &pk, int nloop, int eop, unsigned last)
{
    pk.put(nloop | (eop << 15));
    pk.put(0x90AA4000);
    pk.put(0x34343431);
    pk.put(last);
}
static inline void putPair(Packet &pk, int a, int b)
{
    pk.putShort(a);
    pk.putShort(b);
}

// Lets the growing stains grow, then sends the VU program, the matrix, the sprites' tag and the table of the places in the texture, and by REF each cell
// of the grid that is in view (the grid is halved along its longer side until one cell is left). When 46 or more big stains are in view, the first big one
// of the fullest cell fades out.
void floorDraw(void)
{
    if (!floorDrawEnable)
        return;
    if (!spriteCount)
        return;
    int total = 0;
    int most = 0;
    FloorSprite *fullest = 0;
    if (!gameIsPaused()) {
        for (int i = 0; i < 16; i++) {
            if (!expandList[i].target)
                continue;
            float size = expandList[i].size;
            if (expandList[i].kind == 2)
                size += 0.05f;
            else
                size += 0.2f;
            expandList[i].target[0] = fix(icos(expandList[i].heading) * size);
            expandList[i].target[1] = fix(isin(expandList[i].heading) * size);
            expandList[i].size = size;
            if (expandList[i].full <= size)
                expandList[i].target = 0;
        }
    }
    Packet pk(glistp);
    pk.openTag();
    pk.put(0x11000000);
    pk.alignDirect();
    pk.openDirect();
    pk.openGif(0, 1);
    pk.setReg(GS_TEXFLUSH, 0);
    pk.setReg(GS_TEX0, 0);
    pk.setReg(GS_TEX1, 0x61);
    pk.setReg(GS_ZBUF, zwritesOff);
    pk.setReg(GS_TEST, 0x5001D);
    pk.setReg(GS_ALPHA, 68);
    pk.setColor(0x80808080);
    pk.closeGif();
    pk.closeDirect();
    pk.align();
    pk.closeCnt();
    int program = loadProgram(pk, vu1floorend, vu1floorstart);
    FloorArea stack[32];
    stack[0].mask = 0x8000;
    stack[0].x0 = 0;
    stack[0].y0 = 0;
    stack[0].x1 = 29;
    stack[0].y1 = 29;
    int sp = 1;
    int buffer = 0;
    pk.openTag();
    pk.put(0x6C0503CE);
    pk.putMatrix(worldWorldViewMatrix.m);
    putTag(pk, 0, 1, 4);
    pk.put(0x651603D3);
    putPair(pk, 8, 8); putPair(pk, 1024, 1024); putPair(pk, 1032, 1032); putPair(pk, 1536, 1536);
    putPair(pk, 1032, 1544); putPair(pk, 1536, 2048); putPair(pk, 1032, 8); putPair(pk, 2048, 1024);
    putPair(pk, 1544, 1032); putPair(pk, 2048, 1536); putPair(pk, 1544, 1544); putPair(pk, 2048, 2048);
    putPair(pk, 2056, 8); putPair(pk, 3072, 1024); putPair(pk, 2056, 1032); putPair(pk, 2560, 1536);
    putPair(pk, 2056, 1544); putPair(pk, 2560, 2048); putPair(pk, 8, 1032); putPair(pk, 1024, 2048);
    putPair(pk, 3080, 8); putPair(pk, 4096, 1024);
    pk.put(program | 0x14000000);
    pk.align();
    pk.closeCnt();
    while (sp > 0) {
        sp--;
        int x0 = stack[sp].x0;
        int x1 = stack[sp].x1;
        int y0 = stack[sp].y0;
        int y1 = stack[sp].y1;
        int mask = stack[sp].mask;
        if (x0 < x1 || y0 < y1) {
            if (mask != 0x803F) {
                float box[3][2] = {{cellMin(x0) - 36, cellMin(x1 + 1) + 36}, {cellMin(y0) - 36, cellMin(y1 + 1) + 36},
                                   {worldCameraPos.z - 480.0f, worldCameraPos.z}};
                mask = worldClipCubeToFrustum(box, mask);
                if (!mask)
                    continue;
            }
            if (x1 - x0 > y1 - y0) {
                stack[sp].x0 = x0;
                stack[sp].y0 = y0;
                stack[sp].x1 = (x1 + x0) >> 1;
                stack[sp].y1 = y1;
                stack[sp].mask = mask;
                sp++;
                stack[sp].x0 = ((x1 + x0) >> 1) + 1;
                stack[sp].y0 = y0;
                stack[sp].x1 = x1;
                stack[sp].y1 = y1;
                stack[sp].mask = mask;
                sp++;
            } else {
                stack[sp].x0 = x0;
                stack[sp].y0 = y0;
                stack[sp].x1 = x1;
                stack[sp].y1 = (y1 + y0) >> 1;
                stack[sp].mask = mask;
                sp++;
                stack[sp].x0 = x0;
                stack[sp].y0 = ((y1 + y0) >> 1) + 1;
                stack[sp].x1 = x1;
                stack[sp].y1 = y1;
                stack[sp].mask = mask;
                sp++;
            }
        } else {
            if (!sprGrid[y0 * 30 + x0])
                continue;
            if (mask != 0x803F) {
                float box[3][2] = {{cellMin(x0) - 36, cellMin(x1 + 1) + 36}, {cellMin(y0) - 36, cellMin(y1 + 1) + 36},
                                   {sprGrid[y0 * 30 + x0]->minZ, sprGrid[y0 * 30 + x0]->maxZ}};
                if (!worldClipCubeToFrustum(box, mask))
                    continue;
            }
            openRef(pk, sprGrid[y0 * 30 + x0], 47, sprGrid[y0 * 30 + x0]->count | 0x04000000);
            total += sprGrid[y0 * 30 + x0]->bigCount;
            if (sprGrid[y0 * 30 + x0]->bigCount > most) {
                most = sprGrid[y0 * 30 + x0]->bigCount;
                fullest = sprGrid[y0 * 30 + x0];
            }
            pk.put(unpackCode(buffer, 93, 3, 1));
            buffer ^= 0x200;
        }
    }
    pk.openTag();
    pk.put(0x11000000);
    pk.alignDirect();
    pk.direct(2);
    pk.openGif(0, 1);
    pk.setReg(GS_ZBUF, zwritesOn);
    pk.closeGif();
    pk.closeDma();
    static ResourceMap tex("engine.lmp", "floorsprite.tex");
    unsigned long long *list = glistp;
    glistp = (unsigned long long *)pk.end();
    drawAddToList(list, 0, (_texture *)tex.get(), 0, 0);
    if (total >= 46 && !fadePacket)
        fadePacket = fullest;
    if (fadePacket && fadePacket->bigCount <= 0)
        fadePacket = 0;
    if (!fadePacket)
        return;
    if (g_BloodLevel)
        return;
    int i;
    for (i = 0; i < fadePacket->count; i++)
        if (fadePacket->e[i].big)
            break;
    if (i < fadePacket->count) {
        fadePacket->e[i].a -= 4;
        if (fadePacket->e[i].a < 0) {
            for (int j = i; j < fadePacket->count - 1; j++)
                fadePacket->e[j] = fadePacket->e[j + 1];
            fadePacket->count--;
            fadePacket->bigCount--;
            fadePacket = 0;
        }
    }
}
