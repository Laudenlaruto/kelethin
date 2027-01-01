// srs/VISplashFx: the bolts, the glow and the birds of the splash screen. The classes are partial.
#include "../ptrint.h"
#include "vimath.h"
#include "vitimer.h"
#include "vidictionary.h"
#include "viraster_class.h"
#include "viraster_types.h"

extern "C" {
int rand();
unsigned int VIHashResourceID(const char *name);
}

struct VIFlockPath {
    float x, y, toX, toY;

    VIFlockPath(float ax, float ay, float bx, float by) { x = ax; y = ay; toX = bx; toY = by; }
};

// a picture in the texture
struct VIFrame {
    int x, y, w, h;

    VIFrame(int ax, int ay, int aw, int ah) { x = ax; y = ay; w = aw; h = ah; }
};

static VIVect2 sFlockOffset[4];
static VIFlockPath sFlockPathInfo[3] = {
    VIFlockPath(296.0f, 207.0f, -200.0f, 119.0f),
    VIFlockPath(296.0f, 207.0f, -200.0f, 119.0f),
    VIFlockPath(369.0f, 167.0f, -200.0f, 131.0f),
};
// seven steps of a large bird, seven of a small one
static VIFrame sBirdFrame[2][7] = {
    {
        VIFrame(0, 0, 17, 27),
        VIFrame(19, 0, 17, 27),
        VIFrame(38, 0, 17, 27),
        VIFrame(57, 0, 17, 27),
        VIFrame(76, 0, 17, 27),
        VIFrame(95, 0, 17, 27),
        VIFrame(0, 29, 17, 27),
    },
    {
        VIFrame(19, 29, 8, 13),
        VIFrame(29, 29, 8, 13),
        VIFrame(39, 29, 8, 13),
        VIFrame(49, 29, 8, 13),
        VIFrame(59, 29, 8, 13),
        VIFrame(69, 29, 8, 13),
        VIFrame(79, 29, 8, 13),
    },
};
static VIVect2I sGlowFrame[3] = { VIVect2I(19, 44), VIVect2I(48, 44), VIVect2I(77, 44) };
static VIFrame sBoltFrame[3] = { VIFrame(0, 73, 39, 54), VIFrame(40, 73, 44, 53), VIFrame(84, 73, 43, 54) };

extern unsigned char sBoltPatternData[4][8];

extern VIRaster *sRaster;
extern VIDictionary *sDictionary;
extern int sBirdTex;
extern int sFlockSize;
extern int sFlockPath;
extern int sBirdSize[4];
extern int sNextFlockDelay;     // -1 while the birds fly
extern float sFlockTerp;
extern float sFlockTrans;
extern long sLastAnimTime;
extern int sGlowStep;
extern int sGlowDir;
extern int sNextBoltDelay;      // -1 while there is one
extern int sBoltStep;
extern int sBoltPattern;

// VISplashFxProcess()'s own
extern int bolt_frame __asm__("bolt_frame.1581");
extern int glow_frame __asm__("glow_frame.1582");
extern int anim_frame __asm__("anim_frame.1583");

int VISplashFxProcess(int draw)
{
    if (sNextBoltDelay == -1) {
        bolt_frame += 140;
        if (bolt_frame > 256) {
            bolt_frame -= 256;
            sBoltStep++;
        }
        if (sBoltStep < 8) {
            int shape = sBoltPatternData[sBoltPattern][sBoltStep];
            if (shape) {
                VIFrame &frame = sBoltFrame[shape - 1];
                if (draw)
                    sRaster->Blit(sBirdTex, 0, VIVect2I(45, 210), VIVect2I(frame.x, frame.y), VIVect2I(frame.w, frame.h), VIALPHABLEND_3, 1.0f);
            }
        } else {
            sNextBoltDelay = (rand() & 0xFF) + 150;
        }
    } else if (sNextBoltDelay == 0) {
        sNextBoltDelay = -1;
        sBoltStep = 0;
        sBoltPattern = rand() & 3;
        bolt_frame = 0;
    } else {
        sNextBoltDelay--;
    }

    glow_frame += 66;
    if (glow_frame > 256) {
        glow_frame -= 256;
        sGlowStep += sGlowDir;
        sGlowStep = sGlowStep >= 2 ? 2 : sGlowStep < 0 ? 0 : sGlowStep;
        sGlowDir = rand() & 1 ? 1 : -1;
    }
    if (draw)
        sRaster->Blit(sBirdTex, 0, VIVect2I(562, 185), sGlowFrame[sGlowStep], VIVect2I(27, 25), VIALPHABLEND_3, 1.0f);

    long now = VITimer::GetTime();
    int elapsed = (int)(now - sLastAnimTime);
    sLastAnimTime = now;
    anim_frame += elapsed * 4;
    if (anim_frame >= 0xC00)
        anim_frame -= 0xC00;
    int i;
    if (sNextFlockDelay == -1) {
        VIFlockPath &path = sFlockPathInfo[sFlockPath];
        VIVect2 at;
        at.x = path.x + (path.toX - path.x) * sFlockTerp;
        at.y = path.y + (path.toY - path.y) * sFlockTerp;
        sFlockTrans = LESSER(sFlockTrans + 0.04f, 0.7f);
        for (i = 0; i < sFlockSize; i++) {
            int step = ((anim_frame >> 8) + i * 5) % 12;
            if (step >= 7)
                step = 12 - step;
            if (draw) {
                sRaster->Blit(sBirdTex, 4, VIVect2I((int)(at.x + sFlockOffset[i].x), (int)(at.y + sFlockOffset[i].y)), VIVect2I(sBirdFrame[sBirdSize[i]][step].x, sBirdFrame[sBirdSize[i]][step].y),
                              VIVect2I(sBirdFrame[sBirdSize[i]][step].w, sBirdFrame[sBirdSize[i]][step].h), VIALPHABLEND_3, sFlockTrans);
            }
            switch (i) {
            case 1:
                sFlockOffset[i].x += 0.11f;
                break;
            case 2:
                sFlockOffset[i].x += 0.06f;
                sFlockOffset[i].y += 0.12f;
                break;
            case 3:
                sFlockOffset[i].x += 0.09f;
                sFlockOffset[i].y += 0.045f;
                break;
            }
        }
        sFlockTerp += (float)elapsed * 0.0001 * 0.73f;
        if (sFlockTerp >= 1.0f)
            sNextFlockDelay = (rand() & 0x7F) + 100;
    } else if (sNextFlockDelay == 0) {
        sNextFlockDelay = -1;
        sFlockSize = (rand() & 3) + 1;
        sFlockPath = rand() % 3;
        for (i = 0; i < sFlockSize; i++) {
            sBirdSize[i] = rand() & 1;
            sFlockOffset[i].x = ((rand() & 0x3F) - 31) * 1.2f;
            sFlockOffset[i].y = ((rand() & 0x3F) - 31) * 0.5f;
        }
        sFlockTerp = 0.0f;
        sFlockTrans = 0.0f;
    } else {
        sNextFlockDelay--;
    }
    return 0;
}

void VISplashFxReset();

int VISplashFxInit(VIRaster *raster, VIDictionary *dictionary)
{
    VIResourceType type;
    sRaster = raster;
    sDictionary = dictionary;
    sBirdTex = -1;
    if (!dictionary->Find(VIHashResourceID("Bird_Animation.tga"), type, sBirdTex))
        return -1;
    VISplashFxReset();
    return 0;
}

void VISplashFxFree()
{
    if (sBirdTex)
        sRaster->ReleaseSurface(sBirdTex, *sDictionary);
    sBirdTex = -1;
}

void VISplashFxReset()
{
    sLastAnimTime = VITimer::GetTime();
    sNextFlockDelay = 0;
    sNextBoltDelay = (rand() & 0xFF) + 0x96;
    sGlowStep = 0;
    sGlowDir = 1;
}
