// Lighting (main/Light).
#ifndef LIGHT_H
#define LIGHT_H

#include "../ptrint.h"
#include "item.h"
#include "creature.h"   // sqrtf
#include "lightstruct.h"

// The scene lighting block (0x38 bytes). Field meanings are inferred from lightResetOptionalParams.
struct SceneLights {
    Point3 dir0;                // 0x00
    Point3 dirA;                // 0x0C: primary directional (view space source)
    Point3 dirB;                // 0x18: secondary directional
    unsigned char colA[4];      // 0x24: primary directional colour (a at 0x27 is shared)
    unsigned char colB[4];      // 0x28
    unsigned char colC[4];      // 0x2C
    unsigned char ambient[4];   // 0x30: r, g, b, a
    int pad34;
};

struct Box {
    Point3 min;                 // 0x00
    Point3 max;                 // 0x0C
};

// The part of a world polyset header that lightSetupForWorld reads.
struct ParticleEmitterData;
struct PolysetHeader {
    FILE_POINTER(ParticleEmitterData) emitter; // 0x00: the state of the particle emitter, for an emitter polyset
    unsigned dynLight;          // 0x04: bit 31 = flag, low bits = number of its dynamic light slot + 1 (0 = none); for an
                                // emitter polyset, its emitter type
    Box box;                    // 0x08: bounding box
    unsigned flags;             // 0x20
    unsigned lightFlags;        // 0x24: bit 0 = lights are directional (use the matrix below)
    int x4, y4, z4;             // 0x28: where the polyset sits, in quarter units (an emitter's position)
    union {
        int dirFlags;           // 0x34: bit 16 = negate x, bit 17 = negate z, bit 18 = swap x/y
        struct {
            short pad34;
            short yaw;          // 0x36: when lightFlags bit 0 is clear
        };
    };
    short pitch;                // 0x38
};

#ifdef PACKET_BUILDER
extern char supersampleMode;
int engineGetField();

// GS registers, as the A+D data of a GIF tag names them.
enum {
    GS_PRIM = 0x00, GS_RGBAQ = 0x01, GS_ST = 0x02, GS_UV = 0x03, GS_XYZ2 = 0x05, GS_TEX0 = 0x06, GS_CLAMP = 0x08, GS_FOG = 0x0A,
    GS_TEX1 = 0x14, GS_PRMODECONT = 0x1A, GS_PRMODE = 0x1B, GS_SCANMSK = 0x22, GS_FOGCOL = 0x3D, GS_TEXFLUSH = 0x3F, GS_SCISSOR = 0x40, GS_SCISSOR_2 = 0x41, GS_ALPHA = 0x42, GS_ALPHA_2 = 0x43, GS_DIMX = 0x44, GS_DTHE = 0x45,
    GS_TEST = 0x47, GS_TEST_2 = 0x48, GS_ZBUF = 0x4E, GS_ZBUF_2 = 0x4F
};
#endif

// A GS/VIF packet under construction: words are appended at `cur`.
struct Packet {
    unsigned *cur;              // 0x00
    unsigned *tag;              // 0x04: the last DMA tag written (animLoadIdentityMatricies)
    unsigned *gif;              // 0x08: the GIF tag of the open GS packet (_textureDrawColor)
    int *vif;                   // 0x0C: its DIRECT code

#ifdef PACKET_BUILDER       // the texture and font units: how the original built its packets
    Packet() {}

    Packet(void *start) { cur = (unsigned *)start; }
    // Where the next packet can start.
    unsigned *end() { return cur; }
    // Leaves room for `n` bytes that are filled in later.
    void skip(int n)
    {
        unsigned char *c = (unsigned char *)cur;
        c += n;
        cur = (unsigned *)c;
    }
    // Opens a DMA block; its first two VIF codes go into the tag.
    void openTag()
    {
        tag = cur;
        unsigned char *c = (unsigned char *)cur;
        c += 8;
        cur = (unsigned *)c;
    }
    // Opens a DMA block that starts with a FLUSH.
    void openDma()
    {
        tag = cur;
        cur[2] = 0x11000000;
        cur += 3;
    }
    // A REF tag: the DMA reads `size` quadwords from `data`, then goes on here.
    void ref(void *data, long size)
    {
        ((unsigned long *)cur)[0] = ((long)DMA_ADDRESS(data) << 32) | size | 0x30000000;
        ((unsigned long *)cur)[1] = 0;
        tag = cur;
        cur += 4;
    }
    // A CNT tag of nothing but a VIF code.
    void mscal(unsigned code)
    {
        tag = cur;
        ((unsigned long *)cur)[0] = 0x10000000;
        ((unsigned long *)cur)[1] = code;
        cur += 4;
    }
    // Opens a DIRECT block (closeDirect fills its size in), or one of a known size.
    void put(unsigned word) { *cur++ = word; }
    void putByte(unsigned char b)
    {
        unsigned char *c = (unsigned char *)cur;
        *c++ = b;
        cur = (unsigned *)c;
    }
    void putShort(short x)
    {
        *(short *)cur = x;
        cur = (unsigned *)((short *)cur + 1);
    }
    void putFloat(float x) { *(float *)cur++ = x; }
    void putMatrix(const float *m)
    {
        putFloat(m[0]);
        putFloat(m[1]);
        putFloat(m[2]);
        putFloat(m[3]);
        putFloat(m[4]);
        putFloat(m[5]);
        putFloat(m[6]);
        putFloat(m[7]);
        putFloat(m[8]);
        putFloat(m[9]);
        putFloat(m[10]);
        putFloat(m[11]);
        putFloat(m[12]);
        putFloat(m[13]);
        putFloat(m[14]);
        putFloat(m[15]);
    }
    void openDirect()
    {
        unsigned *q = cur;
        vif = (int *)q;
        *q = 0x50000000;
        cur = q + 1;
    }
    void direct(int size) { *cur++ = 0x50000000 | size; }
    // Opens a GIF tag for register writes (A+D); closeGif fills the count in.
    void openGif(int nloop, int eop)
    {
        ((unsigned long *)cur)[0] = (1UL << 60) | ((unsigned long)eop << 15) | nloop;
        ((unsigned long *)cur)[1] = 0xE;
        gif = cur;
        cur += 4;
    }
    // Both at once, for a DIRECT block that is one GIF packet (modelDraw).
    void openDirectGif(int nloop, int eop)
    {
        unsigned *direct = cur;
        *cur++ = 0x50000000;
        ((unsigned long *)cur)[0] = (1UL << 60) | ((unsigned long)eop << 15) | nloop;
        ((unsigned long *)cur)[1] = 0xE;
        gif = cur;
        unsigned *next = cur + 4;
        vif = (int *)direct;
        cur = next;
    }
    // The tag of a list of `nreg` registers per loop (the count is filled in later).
    void openRegList(int nloop, int eop, int nreg, unsigned long regs)
    {
        ((unsigned long *)cur)[0] = ((unsigned long)nreg << 60) | (1UL << 58) | ((unsigned long)eop << 15) | nloop;
        ((unsigned long *)cur)[1] = regs;
        cur += 4;
    }
    void setReg(int reg, unsigned long data)
    {
        ((unsigned long *)cur)[0] = data;
        ((unsigned long *)cur)[1] = reg;
        cur += 4;
    }
    void setUV(int u, int v) { setReg(GS_UV, u | (v << 16)); }
    void setXY(int x, int y) { setReg(GS_XYZ2, x | ((long)y << 16) | (0xA000L << 20)); }
    void setColor(unsigned color)
    {
        cur[0] = color;
        *(float *)&cur[1] = 0.0f;       // Q
        ((unsigned long *)cur)[1] = 1;
        cur += 4;
    }
    // A texel and a colour of a textured vertex in perspective (q = 1 / depth).
    void setST(float s, float t)
    {
        ((float *)cur)[0] = s;
        ((float *)cur)[1] = t;
        ((unsigned long *)cur)[1] = GS_ST;
        cur += 4;
    }
    void setColorQ(unsigned color, float q)
    {
        cur[0] = color;
        ((float *)cur)[1] = q;
        ((unsigned long *)cur)[1] = GS_RGBAQ;
        cur += 4;
    }
    // DIMX: the dither matrix.
    void setDither(int d00, int d01, int d02, int d03, int d10, int d11, int d12, int d13,
                   int d20, int d21, int d22, int d23, int d30, int d31, int d32, int d33)
    {
        setReg(GS_DIMX, (long)d00 | ((long)d01 << 4) | ((long)d02 << 8) | ((long)d03 << 12) |
               ((long)d10 << 16) | ((long)d11 << 20) | ((long)d12 << 24) | ((long)d13 << 28) |
               ((long)d20 << 32) | ((long)d21 << 36) | ((long)d22 << 40) | ((long)d23 << 44) |
               ((long)d30 << 48) | ((long)d31 << 52) | ((long)d32 << 56) | ((long)d33 << 60));
    }
    // FOGCOL.
    void setFogColor(int r, int g, int b) { setReg(GS_FOGCOL, r | (g << 8) | (b << 16)); }
    // TEST_1, and the same for the second context.
    void setTest(int ate, int atst, int aref, int afail, int date, int datm, int zte, int ztst)
    {
        setReg(GS_TEST, ate | (atst << 1) | (aref << 4) | (afail << 12) | (date << 14) | (datm << 15) | (zte << 16) | (ztst << 17));
    }
    void setTest2(int ate, int atst, int aref, int afail, int date, int datm, int zte, int ztst)
    {
        setReg(GS_TEST_2, ate | (atst << 1) | (aref << 4) | (afail << 12) | (date << 14) | (datm << 15) | (zte << 16) | (ztst << 17));
    }
    // SCISSOR_1, SCISSOR_2.
    void scissor(int x0, int y0, int x1, int y1)
    {
        setReg(GS_SCISSOR, x0 | ((long)x1 << 16) | ((long)y0 << 32) | ((long)y1 << 48));
    }
    void scissor2(int x0, int y0, int x1, int y1)
    {
        setReg(GS_SCISSOR_2, x0 | ((long)x1 << 16) | ((long)y0 << 32) | ((long)y1 << 48));
    }
    // The same for a rectangle on the screen: supersampling doubles its width and moves an odd line by a field.
    void setScissor(int x0, int y0, int x1, int y1)
    {
#ifdef FAYDARK_PC
        extern void (*drawingShown)(int fresh, int red, int green, int blue, bool black);
        if (supersampleMode && drawingShown) {      // the line itself: there are no fields
            scissor(x0 * 2, y0, x1 * 2 - 1, y1 - 1);
            return;
        }
#endif
        if (supersampleMode) {
            y1 = ((y1 >> 1) + (engineGetField() & 1) * (y1 & 1)) * 2 - 1;
            scissor(x0 * 2, y0, x1 * 2 - 1, y1);
        } else
            scissor(x0, y0, x1, y1);
    }
    void closeGif()
    {
        *(unsigned long *)gif |= (((unsigned long *)cur - (unsigned long *)gif) - 2) >> 1;
    }
    void closeDirect() { *vif |= ((char *)cur - (char *)vif - 4) >> 4; }
    // Fills up to a quadword boundary, or to the last word of one (for a DIRECT code).
    void align()
    {
        unsigned char *c = (unsigned char *)cur;
        while ((ptrint)c & 0xF)
            *c++ = 0;
        cur = (unsigned *)c;
    }
    void alignDirect()
    {
        unsigned char *c = (unsigned char *)cur;
        while (((ptrint)c & 0xF) != 0xC)
            *c++ = 0;
        cur = (unsigned *)c;
    }
    void setCnt(int n) { *(long *)tag = n | 0x10000000; }
    // Fills in the DMA tag's size; the chain goes on behind the block.
    void closeCnt()
    {
        *(long *)tag = ((((unsigned long *)cur - (unsigned long *)tag) - 2) >> 1) | 0x10000000;
    }
    // Ends the chain: the last tag becomes the closing one when it can, else an END tag follows.
    void endDma()
    {
        if (((*(long *)tag >> 28) & 7) == 1) {
            *(long *)tag = (*(long *)tag & ~0x70000000) | 0x60000000;
        } else {
            ((unsigned long *)cur)[0] = 0x60000000;((unsigned long *)cur)[1] = 0;tag = 0;cur += 4;
        }
    }
    void closeDma()
    {
        closeCnt();
        endDma();
    }
#endif
};

struct _worldHeader;
extern _worldHeader *world;
float worldQueryLightMap(_worldHeader *header, Point3 pos);

extern Light *lightGrid[];
extern Light *offTheGrid_00486848;

// The lights that shade a character: three (x, y, attenuation) byte triples, then the scene direction.
struct LightResult {
    signed char light[3][3];    // 0x00
    signed char dirX;           // 0x09
    signed char dirY;           // 0x0A
    signed char flags;          // 0x0B
};

extern Light *saveBestList[3];
extern int saveValid;
void lightCharacterShadow(Point3 pos, LightResult *out);

struct Matrix34;
extern SceneLights scene;
extern SceneLights savedScene;
extern float worldCharViewMatrix[16];
extern Point3 worldCameraPos;
void lightVU0StoppedProcessing();
extern Point3 charDirectDir;
extern Point3 charDirectDir2;
extern Matrix34 worldCameraMatrix;
Point3 *matTransform34Vec(Point3 *out, Matrix34 *m, Point3 *in);
void transformSceneLightTask();
extern short charAmbient[4];
extern short charDirect[4];
extern short charDirect2[4];
extern int ambientOnly;
extern int disableVolumetricLighting;
extern int interfaceMode;
extern float globalCharLightScale;
extern float charScaleR;
extern float charScaleG;
extern float charScaleB;

inline int maxInt(int a, int b) { return a > b ? a : b; }

extern const char D_00461DD0[];  // "transformSceneLight"
void engineAddTask(void (*task)(), int priority, char *name, int flags);
void lightInit();
void lightSetSceneLights(Point3 dir, int r, int g, int b, int a, int ar, int ag, int ab, int aa, int level);
void lightPushSceneLights(Point3 dir, int r, int g, int b, int a, int ar, int ag, int ab, int aa, int level);
void lightSetColorScale(float r, float g, float b);
void lightResetOptionalParams();
void lightAdd(Light *l);

// Copying a linked light registers the copy in the light grid on its own.
inline Light::Light(const Light &o)
{
    *this = o;
    if (next || prev) {
        next = 0;
        prev = 0;
        lightAdd(this);
    }
}
void lightActivate(Light *l);
void lightDeactivate(Light *l);
void lightUpdatePosition(Light *l);
void lightClear();
void lightPopSceneLights();
void lightSetPrimaryDirectional(Point3 dir, short *color);
void lightSetSecondaryDirectional(Point3 dir, short *color);
void lightGetAmbient(short *out);
void lightSetAmbientOffset(short *offset);
void lightSetAmbientColor(short *color);
void lightSetAmbientOnly();
void lightDisableLocalLights();
void lightDisableVolumetricLighting();
void lightGlobalCharLightScale(float scale);
void lightSetCharLightBoost(float boost);
void findLightsInBox_forWorld(Box box, Light **out, int max);
void findLightsAtPoint(Point3 pos, Light **out, int max);
unsigned lightFloorSprite(Point3 pos);
void lightSetupAmbientAndDirOnly(Packet *pkt, Point3 pos, float scale);
void lightSetupAmbientWorld(Packet *pkt, int level);
void lightSetupAmbientOnly(Packet *pkt);
int lightSetupForWorld(Packet *pkt, PolysetHeader *hdr);
void lightSetupNonDirectionalDirectional(Packet *pkt);

#endif
