// drawWorldObject and drawWorldPolyset (unit main/worldInitWorld), in a file of their own. drawWorldPolyset is exact only with drawWorldObject
// defined above it (0x179b84).
#define PACKET_BUILDER
#define MODEL_DRAWING
#include "../ptrint.h"
#include "prop.h"
#include "texture.h"
#include "world.h"
#include "vec.h"
#include "light.h"
#include "particle.h"
#include "model.h"
#include "animationstate.h"

extern unsigned long long *glistp;
extern int frameNm;
extern signed char worldLastDrawSucceded;
int gameIsPaused();
void texCacheData(_texture *t, int page);
void drawWaterPatch(_worldHeader *w, PolysetHeader *ps, int priority);
struct _drawRecord *drawAddToList(void *list, int priority, _texture *tex, _drawRecord *rec, int flag);

extern "C" int sprintf(char *, const char *, ...);

// What a tile entity's polyset header points at.
struct WorldObject {
    char lump[0x50];            // 0x00: the lump the model is in
    char model[0x50];           // 0x50: its name
    FILE_POINTER(_modelHeader) header; // 0xA0
    FILE_POINTER(_texture) texture; // 0xA4
    FILE_POINTER(AnimationHeader) anim; // 0xA8
    int flags;                  // 0xAC
};
extern "C" char *strcpy(char *, const char *);
extern "C" char *strchr(const char *, int);
extern float worldTileEntityLightScale;
void lightSetupForCharacter(Packet *p, Point3 at);
void *lumpFindResource(char *lump, char *name);
void modelDrawCharacter(Packet *p, _modelHeader *m, long hide, int lod);
void animLoadBoneMatricies(Packet *p, AnimationState *a);
void animRandomizeTime(AnimationState *a);

// Draws a model that belongs to the world (a "tile entity"): the first time it loads its model, texture and animation from the lump. The animation
// runs in one of the 64 shared animation states. Then a packet is built: the GS state, the view matrix turned by the entity's flags (or angle) and
// moved to its place, the lights, the bones and the model.
void drawWorldObject(_worldHeader *w, PolysetHeader *ps, int priority)
{
    WorldObject *obj = (WorldObject *)(ParticleEmitterData *)ps->emitter;
    if (!obj->header) {
        char lump[160];
        char name[160];
        char file[160];
        sprintf(lump, "%s.lmp", obj->lump);
        strcpy(name, obj->model);
        if (strchr(name, '_')) {
            *strchr(name, '_') = 0;
            obj->flags |= 0x10;
        }
        sprintf(file, "%s.vif", name);
        obj->header = (_modelHeader *)lumpFindResource(lump, file);
        sprintf(file, "%s.tex", name);
        obj->texture = (_texture *)lumpFindResource(lump, file);
        sprintf(file, "%s.anm", name);
        obj->anim = (AnimationHeader *)lumpFindResource(lump, file);
    }
    AnimationState *anim = 0;
    if (obj->anim) {
        if (!ps->dynLight) {
            for (int i = 0; i < 64; i++) {
                WorldAnim *a = &worldAnimation[i];
                if (!a->state.count) {
                    animAdd(&a->state, obj->anim, 1);
                    animRandomizeTime(&a->state);
                }
                if ((AnimationHeader *)a->state.slots[0].anim == obj->anim) {
#ifdef FAYDARK_PC
                    *(FILE_POINTER(WorldAnim) *)&ps->dynLight = a;      // PC64: worldAnimation has to lie in the game's memory
#else
                    ps->dynLight = (unsigned)a;
#endif
                    break;
                }
            }
        }
        if (ps->dynLight)
#ifdef FAYDARK_PC
            anim = &(*(FILE_POINTER(WorldAnim) *)&ps->dynLight)->state;
#else
            anim = (AnimationState *)ps->dynLight;
#endif
    }
    Packet pk(glistp);
    pk.openTag();
    pk.put(0x11000000);
    _modelHeader *m = obj->header;
    pk.alignDirect();
    pk.direct(5);
    pk.openGif(0, 1);
    pk.setReg(GS_TEXFLUSH, 0);
    pk.setReg(GS_TEX0, 0);
    pk.setReg(GS_ALPHA, m->alpha);
    pk.setReg(GS_TEST, 0x507F5);
    pk.closeGif();
    Point3 pos(ps->x4 * 0.25f, ps->y4 * 0.25f, ps->z4 * 0.25f);
    pk.put(0x6C04C000);
    if (ps->lightFlags & 1) {
        int swap = ((unsigned)ps->dirFlags >> 18) & 1;
        unsigned short row = swap;
        int other = swap ^ 1;
        if (ps->dirFlags & 0x10000) {
            pk.putFloat(-worldCharViewMatrix[row * 4 + 0]);
            pk.putFloat(-worldCharViewMatrix[row * 4 + 1]);
            pk.putFloat(-worldCharViewMatrix[row * 4 + 2]);
            pk.putFloat(-worldCharViewMatrix[row * 4 + 3]);
        } else {
            pk.putFloat(worldCharViewMatrix[row * 4 + 0]);
            pk.putFloat(worldCharViewMatrix[row * 4 + 1]);
            pk.putFloat(worldCharViewMatrix[row * 4 + 2]);
            pk.putFloat(worldCharViewMatrix[row * 4 + 3]);
        }
        if (ps->dirFlags & 0x20000) {
            pk.putFloat(-worldCharViewMatrix[other * 4 + 0]);
            pk.putFloat(-worldCharViewMatrix[other * 4 + 1]);
            pk.putFloat(-worldCharViewMatrix[other * 4 + 2]);
            pk.putFloat(-worldCharViewMatrix[other * 4 + 3]);
        } else {
            pk.putFloat(worldCharViewMatrix[other * 4 + 0]);
            pk.putFloat(worldCharViewMatrix[other * 4 + 1]);
            pk.putFloat(worldCharViewMatrix[other * 4 + 2]);
            pk.putFloat(worldCharViewMatrix[other * 4 + 3]);
        }
    } else {
        WorldEntry *entry = (WorldEntry *)ps;
        float c = entry->doorCos * 0.00003051851f;
        float s = entry->doorSin * 0.00003051851f;
        pk.putFloat(c * worldCharViewMatrix[0] + s * worldCharViewMatrix[4]);
        pk.putFloat(c * worldCharViewMatrix[1] + s * worldCharViewMatrix[5]);
        pk.putFloat(c * worldCharViewMatrix[2] + s * worldCharViewMatrix[6]);
        pk.putFloat(c * worldCharViewMatrix[3] + s * worldCharViewMatrix[7]);
        if (ps->lightFlags & 0x40) {
            pk.putFloat(s * worldCharViewMatrix[0] - c * worldCharViewMatrix[4]);
            pk.putFloat(s * worldCharViewMatrix[1] - c * worldCharViewMatrix[5]);
            pk.putFloat(s * worldCharViewMatrix[2] - c * worldCharViewMatrix[6]);
            pk.putFloat(s * worldCharViewMatrix[3] - c * worldCharViewMatrix[7]);
        } else {
            pk.putFloat(-s * worldCharViewMatrix[0] + c * worldCharViewMatrix[4]);
            pk.putFloat(-s * worldCharViewMatrix[1] + c * worldCharViewMatrix[5]);
            pk.putFloat(-s * worldCharViewMatrix[2] + c * worldCharViewMatrix[6]);
            pk.putFloat(-s * worldCharViewMatrix[3] + c * worldCharViewMatrix[7]);
        }
    }
    pk.putFloat(worldCharViewMatrix[8]);
    pk.putFloat(worldCharViewMatrix[9]);
    pk.putFloat(worldCharViewMatrix[10]);
    pk.putFloat(worldCharViewMatrix[11]);
    pk.putFloat(worldCharViewMatrix[12] + worldCharViewMatrix[0] * pos.x + worldCharViewMatrix[4] * pos.y + worldCharViewMatrix[8] * pos.z);
    pk.putFloat(worldCharViewMatrix[13] + worldCharViewMatrix[1] * pos.x + worldCharViewMatrix[5] * pos.y + worldCharViewMatrix[9] * pos.z);
    pk.putFloat(worldCharViewMatrix[14] + worldCharViewMatrix[2] * pos.x + worldCharViewMatrix[6] * pos.y + worldCharViewMatrix[10] * pos.z);
    pk.putFloat(worldCharViewMatrix[15] + worldCharViewMatrix[3] * pos.x + worldCharViewMatrix[7] * pos.y + worldCharViewMatrix[11] * pos.z);
    pk.put(priority | 0x04000000);
    pk.put(0x14000002);
    if (obj->flags & 4)
        lightDisableVolumetricLighting();
    if (obj->flags & 1) {
        lightSetupForCharacter(&pk, pos);
    } else if (obj->flags & 2) {
        lightSetupNonDirectionalDirectional(&pk);
    } else if (obj->flags & 8) {
        short color[4] = {128, 128, 128, 0};
        lightSetAmbientColor(color);
        lightSetupAmbientOnly(&pk);
    } else {
        lightSetupAmbientAndDirOnly(&pk, pos, worldTileEntityLightScale);
    }
    if (obj->flags & 9)
        lightResetOptionalParams();
    pk.align();
    pk.closeCnt();
    if (!anim) {
        pk.mscal(0x1400001E);
    } else {
        animLoadBoneMatricies(&pk, anim);
        pk.mscal(0x1400000C);
    }
    modelDrawCharacter(&pk, m, -1, 0);
    pk.endDma();
    unsigned long long *list = glistp;
    glistp = (unsigned long long *)pk.end();
    drawAddToList(list, (m->flags & 8) ? 4 : 0, obj->texture, 0, 0);
}

// 1 when any of the bits is set.
static inline int isSet(int bits) { return bits != 0; }

// The VIF code that unpacks `num` vectors (vn, vl: their format) to `addr`, unsigned and relative to TOPS (0xC000).
static inline unsigned vifUnpackTops(int addr, int num, int vn, int vl)
{
    return 0x60000000 | (vn << 26) | (vl << 24) | (num << 16) | 0xC000 | addr;
}

extern signed char textureUncompBufferLocked;
void drawWorldParticleEmitter(PolysetHeader *ps);
void drawWorldDynamicLight(PolysetHeader *ps);

// Draws one entry of the world: water, a model, an emitter and a dynamic light have their own functions. For the rest its texture is asked for
// (nothing is drawn while it is not loaded), then a packet is built: the GS state its flags ask for, the view matrix turned by them, the
// environment map's matrix (flag 0x10), the light of its place, and a REF tag to its VIF data. Levels with flag 1 draw it twice (fog).
void drawWorldPolyset(_worldHeader *w, PolysetHeader *ps, int clip)
{
    _texture *tex = 0;
    if (ps->lightFlags & 0x80) {
        drawWaterPatch(w, ps, clip);
        return;
    }
    if (ps->lightFlags & 0x800) {
        drawWorldObject(w, ps, clip);
        return;
    }
    if ((ps->lightFlags & 0x4000) && !gameIsPaused()) {
        drawWorldParticleEmitter(ps);
        return;
    }
    if ((ps->lightFlags & 0x8000) && !gameIsPaused()) {
        drawWorldDynamicLight(ps);
        return;
    }
    if (textureUncompBufferLocked)
        return;
    int page = ps->pad34;
    if (page == 0)
        return;
    int slot = texturePageTable[page];
    if (slot == -1) {
        worldLastDrawSucceded = 0;
    } else {
        tex = (_texture *)(texturePageLoc[slot] + ps->flags);
        if (!tex->data) {
            texCacheData(tex, page);
            tex = 0;
            worldLastDrawSucceded = 0;
        }
    }
    if (!tex)
        return;
    if (!tex->data)
        return;
    Packet pk(glistp);
    pk.openDma();
    pk.alignDirect();
    pk.direct(5 + isSet(ps->lightFlags & 0x10));
    pk.openGif(0, 1);
    pk.setReg(GS_TEXFLUSH, 0);
    pk.setReg(GS_TEX0, 0);
    if (ps->lightFlags & 0x10) {
        pk.setReg(GS_ALPHA_2, 42);
        pk.setReg(GS_ALPHA, 9);
    } else if (ps->lightFlags & 0x10000) {
        pk.setReg(GS_ALPHA, 72);
    } else if (ps->lightFlags & 0x600) {
        pk.setReg(GS_ALPHA, 1);
    } else {
        pk.setReg(GS_ALPHA, 2);
    }
    if (ps->lightFlags & 0x400)
        pk.setReg(GS_TEST, 0x582F5);
    else
        pk.setReg(GS_TEST, 0x587F4);
    pk.closeGif();
    pk.put(clip | 0x04000000);
    int extra = (ps->lightFlags & 0x10) ? 2 : 0;
    pk.put(vifUnpackTops(0, extra + 4, 3, 0));
    if (ps->lightFlags & 1) {
        int swap = ((unsigned)ps->dirFlags >> 18) & 1;
        unsigned short row = swap;
        int other = swap ^ 1;
        if (ps->dirFlags & 0x10000) {
            pk.putFloat(-worldWorldViewMatrix.m[row * 4 + 0]);
            pk.putFloat(-worldWorldViewMatrix.m[row * 4 + 1]);
            pk.putFloat(-worldWorldViewMatrix.m[row * 4 + 2]);
            pk.putFloat(-worldWorldViewMatrix.m[row * 4 + 3]);
        } else {
            pk.putFloat(worldWorldViewMatrix.m[row * 4 + 0]);
            pk.putFloat(worldWorldViewMatrix.m[row * 4 + 1]);
            pk.putFloat(worldWorldViewMatrix.m[row * 4 + 2]);
            pk.putFloat(worldWorldViewMatrix.m[row * 4 + 3]);
        }
        if (ps->dirFlags & 0x20000) {
            pk.putFloat(-worldWorldViewMatrix.m[other * 4 + 0]);
            pk.putFloat(-worldWorldViewMatrix.m[other * 4 + 1]);
            pk.putFloat(-worldWorldViewMatrix.m[other * 4 + 2]);
            pk.putFloat(-worldWorldViewMatrix.m[other * 4 + 3]);
        } else {
            pk.putFloat(worldWorldViewMatrix.m[other * 4 + 0]);
            pk.putFloat(worldWorldViewMatrix.m[other * 4 + 1]);
            pk.putFloat(worldWorldViewMatrix.m[other * 4 + 2]);
            pk.putFloat(worldWorldViewMatrix.m[other * 4 + 3]);
        }
    } else {
        float c = ps->yaw * 0.00003051851f;
        float s = ps->pitch * 0.00003051851f;
        pk.putFloat(c * worldWorldViewMatrix.m[0] + s * worldWorldViewMatrix.m[4]);
        pk.putFloat(c * worldWorldViewMatrix.m[1] + s * worldWorldViewMatrix.m[5]);
        pk.putFloat(c * worldWorldViewMatrix.m[2] + s * worldWorldViewMatrix.m[6]);
        pk.putFloat(c * worldWorldViewMatrix.m[3] + s * worldWorldViewMatrix.m[7]);
        if (ps->lightFlags & 0x40) {
            pk.putFloat(s * worldWorldViewMatrix.m[0] - c * worldWorldViewMatrix.m[4]);
            pk.putFloat(s * worldWorldViewMatrix.m[1] - c * worldWorldViewMatrix.m[5]);
            pk.putFloat(s * worldWorldViewMatrix.m[2] - c * worldWorldViewMatrix.m[6]);
            pk.putFloat(s * worldWorldViewMatrix.m[3] - c * worldWorldViewMatrix.m[7]);
        } else {
            pk.putFloat(-s * worldWorldViewMatrix.m[0] + c * worldWorldViewMatrix.m[4]);
            pk.putFloat(-s * worldWorldViewMatrix.m[1] + c * worldWorldViewMatrix.m[5]);
            pk.putFloat(-s * worldWorldViewMatrix.m[2] + c * worldWorldViewMatrix.m[6]);
            pk.putFloat(-s * worldWorldViewMatrix.m[3] + c * worldWorldViewMatrix.m[7]);
        }
    }
    pk.putFloat(worldWorldViewMatrix.m[8]);
    pk.putFloat(worldWorldViewMatrix.m[9]);
    pk.putFloat(worldWorldViewMatrix.m[10]);
    pk.putFloat(worldWorldViewMatrix.m[11]);
    pk.putFloat(worldWorldViewMatrix.m[12]);
    pk.putFloat(worldWorldViewMatrix.m[13]);
    pk.putFloat(worldWorldViewMatrix.m[14]);
    pk.putFloat(worldWorldViewMatrix.m[15]);
    if (ps->lightFlags & 0x10) {
        if (ps->lightFlags & 1) {
            Point3 x, y;
            int swap = ((unsigned)ps->dirFlags >> 18) & 1;
            unsigned short row = swap;
            int other = swap ^ 1;
            if (ps->dirFlags & 0x10000) {
                x.x = -worldCameraMatrix.m[row * 3];
                y.x = -worldCameraMatrix.m[row * 3 + 1];
            } else {
                x.x = worldCameraMatrix.m[row * 3];
                y.x = worldCameraMatrix.m[row * 3 + 1];
            }
            if (ps->dirFlags & 0x20000) {
                x.y = -worldCameraMatrix.m[other * 3];
                y.y = -worldCameraMatrix.m[other * 3 + 1];
            } else {
                x.y = worldCameraMatrix.m[other * 3];
                y.y = worldCameraMatrix.m[other * 3 + 1];
            }
            x.z = worldCameraMatrix.m[6];
            y.z = worldCameraMatrix.m[7];
            pk.putFloat(x.x * 6.0f);
            pk.putFloat(y.x * 6.0f);
            pk.putFloat(x.y * 6.0f);
            pk.putFloat(y.y * 6.0f);
            pk.putFloat(x.z * 6.0f);
            pk.putFloat(y.z * 6.0f);
        } else {
            pk.putFloat(worldCameraMatrix.m[0] * 6.0f);
            pk.putFloat(worldCameraMatrix.m[1] * 6.0f);
            pk.putFloat(worldCameraMatrix.m[3] * 6.0f);
            pk.putFloat(worldCameraMatrix.m[4] * 6.0f);
            pk.putFloat(worldCameraMatrix.m[6] * 6.0f);
            pk.putFloat(worldCameraMatrix.m[7] * 6.0f);
        }
        if (levelFlags & 4) {
            pk.putFloat((frameNm & 0x3FF) * 0.25f + 192.0f);
            pk.putFloat(192.0f);
        } else {
            pk.putFloat(192.0f);
            pk.putFloat(192.0f);
        }
    }
    pk.put(0x14000016);
    if (ps->lightFlags & 0x100) {
        ps->lightFlags &= ~0x100;
        lightSetupAmbientWorld(&pk, -230);
        pk.put(0x04000000);
    } else if (ps->lightFlags & 0x2000) {
        lightSetupAmbientWorld(&pk, 230);
        pk.put(0x04000000);
    } else if (ps->lightFlags & 0x200) {
        lightSetupAmbientWorld(&pk, 0);
        pk.put(0x04000000);
    } else if (!lightSetupForWorld(&pk, ps)) {
        pk.put(0x04000001);
    } else {
        pk.put(0x04000000);
    }
    pk.put(0x14000034);
    pk.put(0x30000000);
    pk.put(ps->x4);
    pk.put(ps->y4);
    pk.put(ps->z4);
    pk.put(0);
    pk.align();
    pk.closeCnt();
    pk.ref(ps->emitter, (int)ps->dynLight);
    if (levelFlags & 1) {
        pk.mscal(0x1400003C);
        pk.ref(ps->emitter, (int)ps->dynLight);
    }
    pk.endDma();
    unsigned long long *list = glistp;
    glistp = (unsigned long long *)pk.end();
    drawAddToList(list, (ps->lightFlags & 0x200) ? 4 : 0, tex, 0, 0);
}
