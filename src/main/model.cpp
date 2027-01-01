// main/modelDrawHalo (model drawing and queries)
#define MODEL_DRAWING          // model.h
#define PACKET_BUILDER         // Packet's member functions (light.h)
#include "../ptrint.h"
#include "model.h"
#include "item.h"
#include "light.h"          // Packet
#include "math3d.h"
#include "vec.h"
#include "animationstate.h"

extern int modelOption;             // bits asked for the next model drawn: 1 no z write, 2 position dither, 4 scissor, ...
extern int scx1;                    // scissor rectangle for the next model
extern int scy1;
extern int scx2;
extern int scy2;
extern Point3 attachmentLightPos;   // where an attachment is lit from (modelOption 0x40)
extern HaloDef defaultHalos[];
extern HaloDef *halos;
extern int nmHalos;
extern char modelDrawFade;
extern float modelShadowScale;
extern float shadowBrightness;
extern float globalShadowBrightness;

// Lights the next attachment as if it stood at `at`.
void modelSetRelightAttachment(Point3 at)
{
    modelOption |= 0x40;
    attachmentLightPos = at;
}

// Clips the next model to the rectangle (x in half pixels, 1280 x 448 at most). The doubled x2 is its own variable `w`
// (upstream shape); clamping x2 in place gives another register allocation.
void modelSetScissor(int x1, int y1, int x2, int y2)
{
    x1 <<= 1;
    int w = x2 << 1;
    modelOption |= 0x4;
    if (x1 < 0)
        x1 = 0;
    if (y1 < 0)
        y1 = 0;
    if (w > 0x4FF)
        w = 0x4FF;
    if (y2 > 0x1BF)
        y2 = 0x1BF;
    scx1 = x1;
    scy1 = y1;
    scx2 = w;
    scy2 = y2;
}

// Puts the per-model drawing options back to their defaults.
void modelResetOptionalParams(void)
{
    halos = defaultHalos;
    modelShadowScale = 1.0f;
    shadowBrightness = globalShadowBrightness;
    modelDrawFade = 0;
    nmHalos = 0;
    modelOption = 0;
}

// The chunks of the model shown with the chunk sets in `sets` (bit n = set n) turned on or off.
long long modelGetActiveChunks(_modelHeader *m, int sets)
{
    long long chunks = ~m->chunks;
    if ((m->flags & 2) && sets) {
        ModelChunkSet *set = (ModelChunkSet *)((char *)m + m->setsAt * 16);
        unsigned bits = sets;
        do {
            if (bits & 1) {
                chunks |= set->show;
                chunks &= ~set->hide;
            }
            bits >>= 1;
            set++;
        } while (bits);
    }
    return chunks;
}

// The chunk sets of a model, as they stand behind its header (at setsAt).
struct ModelChunkSets {
    ModelChunkSet set[1];
};

// Whether chunk set `n` changes anything at all.
int modelGetChangePresence(_modelHeader *m, int n)
{
    if (m->flags & 2) {
        ModelChunkSets *sets = (ModelChunkSets *)((char *)m + m->setsAt * 16);
        return sets->set[n].show || sets->set[n].hide;
    }
    return 0;
}

// The box around the parts selected by the bits of `parts`, in model units (an empty selection gives +-100000).
void modelGetBoundingBox(_modelHeader *m, long parts, int *minX, int *minY, int *minZ, int *maxX, int *maxY, int *maxZ)
{
    int x0 = 100000, y0 = 100000, z0 = 100000;
    int x1 = -100000, y1 = -100000, z1 = -100000;
    int n = m->nmParts;
    ModelPart *part = (ModelPart *)((char *)m + 0x28 + m->nmLods * (n * 4 + 4));
    for (int i = n - 1; i >= 0 && parts; i--) {
        int skip = !((int)parts & 1);
        if (!skip) {
            if (part->minX < x0)
                x0 = part->minX;
            if (part->minY < y0)
                y0 = part->minY;
            if (part->minZ < z0)
                z0 = part->minZ;
            if (x1 < part->maxX)
                x1 = part->maxX;
            if (y1 < part->maxY)
                y1 = part->maxY;
            if (z1 < part->maxZ)
                z1 = part->maxZ;
        }
        parts >>= 1;
        part++;
    }
    *minX = x0;
    *minY = y0;
    *minZ = z0;
    *maxX = x1;
    *maxY = y1;
    *maxZ = z1;
}

// Adds the DMA tags that send the parts of the model (level of detail `lod`) that are not in `hide` to the GS; parts
// that follow each other are sent as one block.
void modelDrawCharacter(Packet *p, _modelHeader *m, long hide, int lod)
{
    if (lod < 0)
        lod = 0;
    if (lod > m->nmLods - 1)
        lod = m->nmLods - 1;
    int n = m->nmParts;
    hide &= ~(1L << n);
    FILE_POINTER(char) *ranges = m->tables; ranges += lod * (n + 1);
    char *start = ranges[0];
    for (int i = 0; i <= n; i++) {
        int send = !((int)hide & 1);
        hide >>= 1;
        if (send) {
            char *end = ranges[i];
            if (start != end) {
                p->ref(start, (end - start) >> 4);
            }
            start = ranges[i + 1];
        }
    }
}

void matIdent(Matrix34 *m);
void matScale(Matrix34 *m, float s);
void animGetBoneMatrix(AnimationState *a, int bone, Matrix34 *out);

// The matrix of attachment point `n`: its orientation carried by the bone of the animation state (none: the model
// as it stands), then scaled.
void modelGetAttachmentMatrix(_modelHeader *m, AnimationState *anim, int n, Matrix34 *out, float scale)
{
    Matrix34 bone;
    ModelAttachment *atts = (ModelAttachment *)((char *)m + m->attachAt * 16);
    if (anim) {
        int *boneIndex = &atts[n].bone;
        animGetBoneMatrix(anim, *boneIndex, &bone);
    } else
        matIdent(&bone);
    matMul(out, &atts[n].mat, &bone);
    Matrix34 scaling;
    matIdent(&scaling);
    matScale(&scaling, scale);
    matMul(out, out, &scaling);
}

// The position of attachment point `n` (and its direction) in the space of the animation state's bone.
void modelGetAttachmentPos(_modelHeader *m, AnimationState *anim, int n, Point3 *pos, Point3 *dir)
{
    Matrix34 bone;
    ModelAttachment *atts = (ModelAttachment *)((char *)m + m->attachAt * 16);
    if (anim) {
        int *boneIndex = &atts[n].bone;
        animGetBoneMatrix(anim, *boneIndex, &bone);
    } else
        matIdent(&bone);
    ModelAttachment *att = &atts[n];
    if (pos)
        matTransform(pos, &bone, (Point3 *)&att->mat.m[9]);
    if (dir)
        matTransform34Vec(dir, &bone, (Point3 *)&att->mat.m[3]);
}

// The matrix of attachment point `n` of a character at `at` facing `heading`: the point's orientation carried by the
// bone, with the scale taken out of the rotation, then placed in the world (scaled by `scale`).
void modelGetCharAttachmentMatrix(_modelHeader *m, Point3 at, short heading, AnimationState *anim, int n, Matrix34 *out,
                                  float scale)
{
    Matrix34 bone;
    ModelAttachment *atts = (ModelAttachment *)((char *)m + m->attachAt * 16);
    if (anim) {
        int *boneIndex = &atts[n].bone;
        animGetBoneMatrix(anim, *boneIndex, &bone);
    } else
        matIdent(&bone);
    matMul(out, &atts[n].mat, &bone);
    float inv = 1.0f / scale;
    for (int i = 0; i < 3; i++) {
        out->m[i * 3] *= inv;
        out->m[i * 3 + 1] *= inv;
        out->m[i * 3 + 2] *= inv;
    }
    Matrix34 world;
    matMakeTransYawScale(&world, at, heading + 0x4000, scale);
    matMul(out, out, &world);
}

// For each glow point facing the camera the position is brought to world space (nothing is done with it yet).
void modelProcessGlows(_modelHeader *m, AnimationState *anim, Matrix34 *world)
{
    Matrix34 bone;
    if (m->flags & 0x40) {
        ModelGlow *g = (ModelGlow *)((char *)m + m->glowAt * 16);
        matIdent(&bone);
        for (; g->kind != -1; g++) {
            Point3 dir;
            Point3 *pd = &dir;
            pd->x = g->dx * 0.0078125f;
            dir.y = g->dy * 0.0078125f;
            dir.z = g->dz * 0.0078125f;
            if (anim) {
                animGetBoneMatrix(anim, g->bone, &bone);
                matTransform34Vec(&dir, &bone, &dir);
            }
            matTransform34Vec(&dir, world, &dir);
            if (dir.x * worldCameraMatrix.m[2] + dir.y * worldCameraMatrix.m[5] + dir.z * worldCameraMatrix.m[8] < 0.0f)
                continue;
            Point3 pos;
            Point3 *pp = &pos;
            pp->x = g->px * 0.0625f;
            pos.y = g->py * 0.0625f;
            pos.z = g->pz * 0.0625f;
            if (anim)
                matTransform(&pos, &bone, &pos);
            matTransform(&pos, world, &pos);
        }
    }
}

void matPostRot(Matrix33 *m, int axis, short angle);
float icos(int a);
float isin(int a);

// Turns a point by the angle of `c` and `s`, a model facing the other way than a character.
static inline void turnAbout(Point3 *p, float c, float s)
{
    float x = -p->x;
    float y = p->y;
    p->x = x * c + y * s;
    p->y = x * s - y * c;
}

// The position (and direction) of attachment point `n` of a character at `at` facing `heading`, scaled by `scale`.
void modelGetCharAttachmentPos(_modelHeader *m, Point3 at, short heading, AnimationState *anim, int n, Point3 *pos,
                               Point3 *dir, float scale)
{
    Matrix34 bone;
    ModelAttachment *atts = (ModelAttachment *)((char *)m + m->attachAt * 16);
    if (anim) {
        int *boneIndex = &atts[n].bone;
        animGetBoneMatrix(anim, *boneIndex, &bone);
    } else
        matIdent(&bone);
    ModelAttachment *att = &atts[n];
    if (pos)
        matTransform(pos, &bone, (Point3 *)&att->mat.m[9]);
    if (dir)
        matTransform34Vec(dir, &bone, (Point3 *)&att->mat.m[3]);
    int angle = heading - 0x4000;
    float c = icos(angle);
    float s = isin(angle);
    if (pos) {
        *pos *= scale;
        turnAbout(pos, c, s);
        *pos += at;
    }
    if (dir)
        turnAbout(dir, c, s);
}

// Turns the table offsets of a freshly loaded model into pointers.
void modelInitModel(void *p)
{
    _modelHeader *m = (_modelHeader *)p;
    FILE_POINTER(char) *table = m->tables;
    int n = m->nmParts;
    if (m->nmLods <= 0)
        m->nmLods = 1;
    n++;
    for (int i = 0; i < m->nmLods * n; i++)
        FILE_RELOCATE(table[i], m);
}

// The two ends of the weapon's trail; a model without them gets a default pair. Returns whether the model had its own.
int modelGetWeaponTrailPos(_modelHeader *m, Point3 *a, Point3 *b)
{
    if (!m->trailAt) {
        *a = Point3(0.0f, 4.5f, 0.0f);
        *b = Point3(0.0f, 38.0f, 0.0f);
        return 0;
    }
    Point3 *trail = (Point3 *)((char *)m + m->trailAt * 16);
    *a = trail[0];
    *b = *(Point3 *)((char *)trail + 12);
    return 1;
}

// The number of triangles in the parts selected by the bits of `parts` (of the first level of detail, after all the
// others' tables).
int modelGetNmTri(_modelHeader *m, long parts)
{
    int total = 0;
    int n = m->nmParts;
    ModelPart *part = (ModelPart *)((char *)m + 0x28 + m->nmLods * (n * 4 + 4));
    for (int i = n - 1; i >= 0 && parts; i--) {
        int skip = !((int)parts & 1);
        parts >>= 1;
        if (!skip)
            total += part->nmTris;
        part++;
    }
    return total;
}

struct _texture;
struct _drawRecord;
extern unsigned *glistp;            // where the next display list packet goes
extern float worldScrz;
_drawRecord *drawAddToList(void *list, int a, _texture *tex, _drawRecord *rec, int b);
void modelDrawHalo(Packet *p, _modelHeader *m, char a, HaloDef *halos, int n);
void modelSetupAttachment(Packet *p, _modelHeader *m, _modelHeader *parent, int a);
void modelSetupCharacter(Packet *p, Matrix44 *view, Point3 *at, _modelHeader *m, char a);
void matMakeCharViewMatrix(Matrix44 *m, float a, float b, float screenZ, float c, float d, float nearZ, float farZ);
void animLoadBoneMatricies(Packet *p, AnimationState *anim);

// Retail expands modelDrawCharacter in all the functions below: the file needs -finline-functions (config/cflags.txt).
// Draws the model `m` as the attachment of `parent`, showing the parts not in `hide` at level of
// detail `lod`; the packet is built at glistp and queued with drawAddToList (a2 is the draw priority, rec the record).
void modelDrawAttachment(_modelHeader *m, _texture *tex, int a, _modelHeader *parent, _drawRecord *rec,
                         unsigned long hide, int b, int lod)
{
    Packet pk(glistp);
    if (m) {
        modelSetupAttachment(&pk, m, parent, b);
        if ((m->flags & 0x20) && nmHalos > 0)
            modelDrawHalo(&pk, m, 1, halos, nmHalos);
        modelDrawCharacter(&pk, m, hide, lod);
        pk.endDma();
        void *list = glistp;
        glistp = pk.end();
        drawAddToList(list, a, tex, rec, 0);
    }
}

// The model drawn with a view matrix of its own (no camera): a character view matrix placed by
// `mat`, the model set up with it (and the bones of `anim` when there are some), all its parts at the first level of
// detail.
void modelDrawNoCamera(_modelHeader *m, _texture *tex, int a, Point3 at, Matrix34 *mat, AnimationState *anim)
{
    Matrix44 view;
    Packet pk(glistp);
    matMakeCharViewMatrix(&view, 1.0f, 0.46666664f, worldScrz, 1.0f, 4095.9375f, 18.0f, 1800.0f);
    matMul(&view, mat, &view);
    modelSetupCharacter(&pk, &view, &at, m, 0);
    if (!anim) {
        pk.mscal(0x1400001E);
    } else {
        animLoadBoneMatricies(&pk, anim);
        pk.mscal(0x1400000C);
    }
    modelDrawCharacter(&pk, m, -1, 0);
    pk.endDma();
    void *list = glistp;
    glistp = pk.end();
    drawAddToList(list, a, tex, 0, 0);
}

// Opens a DMA packet holding a GIF block (the model's blend mode and fixed GS settings) and a VU block with the 4x4 `view` matrix.
void modelSetupCharacterWorld(Packet *p, Matrix44 *view, _modelHeader *m)
{
    p->openDma();
    p->alignDirect();
    p->direct(5);
    p->openGif(0, 1);
    p->setReg(GS_TEXFLUSH, 0);
    p->setReg(GS_TEX0, 0);
    p->setReg(GS_ALPHA, m->alpha);
    p->setReg(GS_TEST, 0x507F5);
    p->closeGif();
    p->put(0x04000001);
    p->put(0x6C04C000);
    p->putMatrix(view->m);
    p->put(0x14000016);
    p->put(0x04000001);
    p->put(0x14000034);
    p->put(0x30000000);
    p->put(0);
    p->put(0);
    p->put(0);
    p->put(0);
    p->align();
    p->closeCnt();
}

void lightSetupForCharacter(Packet *p, Point3 at);
extern char modelClippingOn;

// Opens the DMA
// packet of a character: GIF block with the model's register word at 0x18 (or, when `fade` is set, the fade as alpha),
// the glow word at 0x20 for a glowing model (flag 0x10), the 4x4 `view` matrix for the VU, the clipping flag and the
// lights of the character standing at `at`.
void modelSetupCharacter(Packet *p, Matrix44 *view, Point3 *at, _modelHeader *m, char fade)
{
    p->openDma();
    p->alignDirect();
    
    p->direct(5 + ((m->flags & 0x10) >> 4));
    p->openGif(0, 1);
    p->setReg(GS_TEXFLUSH, 0);
    p->setReg(GS_TEX0, 0);
    if (fade)
        p->setReg(GS_ALPHA, ((long)(0x80 - fade) << 32) | 0x64);
    else
        p->setReg(GS_ALPHA, m->alpha);
    if (m->flags & 0x10)
        p->setReg(GS_ALPHA_2, ((long)m->glowAlpha << 32) | 0x64);
    p->setReg(GS_TEST, 0x507F5);
    p->closeGif();
    p->put(0x6C04C000);
    p->putMatrix(view->m);
    p->put(modelClippingOn | 0x04000000);
    p->put(0x14000002);
    lightSetupForCharacter(p, *at);
    p->align();
    p->closeCnt();
}

extern int modelOption;
extern Point3 attachmentLightPos;

// Opens the packet of an
// attachment `m` hung on `parent`: GIF block as for a character, then (when the model has a bone, byte 0x13, or `bone`
// names one) the VU block that places it: the attachment point's 3x4 matrix of the parent, mirrored in x when
// modelOption has 0x80; lit as the character at attachmentLightPos when modelOption has 0x40.
void modelSetupAttachment(Packet *p, _modelHeader *m, _modelHeader *parent, int bone)
{
    p->openDma();
    p->alignDirect();
    
    p->direct(4 + ((m->flags & 0x10) >> 4));
    p->openGif(0, 1);
    p->setReg(GS_TEXFLUSH, 0);
    p->setReg(GS_TEX0, 0);
    p->setReg(GS_ALPHA, m->alpha);
    if (m->flags & 0x10)
        p->setReg(GS_ALPHA_2, ((long)m->glowAlpha << 32) | 0x64);
    p->closeGif();
    if (m->weaponAttach != -1) {
        int part = m->weaponAttach;
        if (bone != -1)
            part = bone;
        ModelAttachment *atts = (ModelAttachment *)((char *)parent + parent->attachAt * 16);
        ModelAttachment *att = &atts[part];
        p->put(0x6001C000);
        p->put(att->bone * 4);
        p->put(0x6C03C001);
        float *s = att->mat.m;
        if (modelOption & 0x80) {
            p->putFloat(-s[0]);
            p->putFloat(s[3]);
            p->putFloat(s[6]);
            p->putFloat(s[9]);
            p->putFloat(-s[1]);
            p->putFloat(s[4]);
            p->putFloat(s[7]);
            p->putFloat(s[10]);
            p->putFloat(-s[2]);
            p->putFloat(s[5]);
            p->putFloat(s[8]);
            p->putFloat(s[11]);
        } else {
            p->putFloat(s[0]);
            p->putFloat(s[3]);
            p->putFloat(s[6]);
            p->putFloat(s[9]);
            p->putFloat(s[1]);
            p->putFloat(s[4]);
            p->putFloat(s[7]);
            p->putFloat(s[10]);
            p->putFloat(s[2]);
            p->putFloat(s[5]);
            p->putFloat(s[8]);
            p->putFloat(s[11]);
        }
        p->put(0x1400001A);
    }
    if (modelOption & 0x40)
        lightSetupForCharacter(p, attachmentLightPos);
    p->align();
    p->closeCnt();
}

extern Matrix34 worldCameraMatrix;
extern Matrix44 worldViewMatrix;
extern Point3 worldCameraPos;
extern char engineCurrentLevelName[];
extern const char D_004634F0[];             // "kelethin"
extern const char D_00463500[];             // "engine.lmp"
extern const char D_00463510[];             // "bigblank.tex"
extern int engineDrawBufferStartAddress;
extern int engineEnvTexAddress;
extern int engineShadowTexAddress;
extern int engineYOffset;
extern int engineScissory1;
extern int engineScissory2;
void matScale(Matrix44 *m, float s);

// TEX0 of a texture that is drawn to (one of the engine's work textures).
static inline void setTex(Packet &p, int reg, int tbp, int tbw, int psm, int tw, int th, int tcc, int tfx, int cbp, int cpsm, int csa, int cld)
{
    p.setReg(reg, (long)(tbp | (tbw << 14) | (psm << 20) | (tw << 26)) | ((long)th << 30) | ((long)tcc << 34) | ((long)tfx << 35) | ((long)cbp << 37) |
                      ((long)cpsm << 51) | ((long)csa << 56) | ((long)cld << 61));
}
// FRAME_2, from an address in bytes.
static inline void setFrame2(Packet &p, long address, int width, int psm) { p.setReg(0x4D, (address >> 13) | ((width << 16) | (psm << 24))); }
static inline void setXYZ(Packet &p, int x, int y, int z) { p.setReg(GS_XYZ2, x | ((long)y << 16) | ((long)z << 32)); }
static inline unsigned packColor(int r, int g, int b, int a) { return (long)r | ((long)g << 8) | ((long)b << 16) | ((long)a << 24); }
static inline int toFixed(float v) { return (int)(v * 16.0f); }        // 12.4, as the GS takes coordinates

// A light as lightCharacterShadow gives it: which way it falls and how much of it there is.
struct ShadowLight {
    signed char x, y;
    signed char bright;
};
static inline int shadowLevel(int bright) { return (int)(bright * shadowBrightness); }

// Draws the shadow of a model on the floor: for each of the (at most four) lights it stands in, the parts of the model that throw one are drawn flat, seen
// from the light, into the shadow texture (128 x 128), which then goes on a square on the floor behind the model. The floor is the second lowest height
// around the model, unless `fixed` is set (then only the brightest light counts and the floor is the model's own height); -1 = the same however far away.
_drawRecord *modelDrawShadow(_modelHeader *m, int bucket, Matrix34 *mat, AnimationState *anim, char fixed)
{
    Packet other;           // retail keeps 16 bytes of stack that nothing touches (0x169848)
    if (!m->shadowAt)
        return 0;
    float inv = 1.0f / modelShadowScale;
    float half = modelShadowScale * 42.0f;
    if (fixed != -1) {
        Point3 at(mat->m[9], mat->m[10], mat->m[11]);
        Point3 d = at - worldCameraPos;
        Point3 dir(worldViewMatrix.m[2], worldViewMatrix.m[6], worldViewMatrix.m[10]);
        if (dot(d, dir) > -3000.0f)
            return 0;
    }
    float floor;
    if (!fixed && world) {
        Point3 at(mat->m[9], mat->m[10], mat->m[11]);
        Point2 around[5] = { Point2(0.0f, 0.0f), Point2(-36.0f, -36.0f), Point2(-36.0f, 36.0f), Point2(36.0f, -36.0f), Point2(36.0f, 36.0f) };
        float second = 100000.0f;
        float lowest = 100000.0f;
        for (int i = 0; i < 5; i++) {
            float h = worldFindHeight(world, Point3(at.x + around[i].x, at.y + around[i].y, at.z), 5.0f);
            if (h < lowest) {
                second = lowest;
                lowest = h;
            } else if (h < second)
                second = h;
        }
        floor = second;
        if (mat->m[11] < floor)
            floor = mat->m[11];
    } else
        floor = mat->m[11];
    if (strcmp(engineCurrentLevelName, D_004634F0) == 0 && floor <= mat->m[11] - 190.0f)
        floor = mat->m[11];
    Packet pk(glistp);
    pk.openTag();
    pk.put(0x11000000);
    pk.alignDirect();
    pk.openDirect();
    pk.openGif(0, 1);
    pk.setReg(GS_TEXFLUSH, 0);
    pk.setReg(GS_TEX0, 0);
    pk.setReg(0x4D, 0x02020000);                    // FRAME_2: the shadow texture
    pk.setTest2(1, 0, 0, 1, 0, 0, 1, 1);
    pk.setReg(0x19, 0x7C00 | (0x7C00L << 32));      // XYOFFSET_2
    pk.scissor2(0, 0, 127, 127);
    pk.setDither(0, 3, 0, 3, 2, 1, 2, 1, 0, 3, 0, 3, 2, 1, 2, 1);
    setTex(pk, 7, engineShadowTexAddress >> 8, 1, 0, 5, 5, 0, 0, 0, 0, 0, 1);
    pk.setReg(0x15, 1);                             // TEX1_2
    pk.setReg(GS_ALPHA_2, 0x68 | (0x80L << 32));
    pk.setTest(1, 0, 0, 1, 0, 0, 1, 2);
    pk.setReg(GS_ALPHA, 0xA1 | (0x80L << 32));
    pk.closeGif();
    pk.closeDirect();
    pk.closeCnt();
    if (!anim)
        pk.mscal(0x1400001E);
    else
        animLoadBoneMatricies(&pk, anim);
    ShadowLight lights[4];
    Point3 place(mat->m[9], mat->m[10], mat->m[11]);
    lightCharacterShadow(place, (LightResult *)lights);
    int least = 1;
    if (fixed) {
        for (int i = 0; i < 4; i++)
            least = lights[i].bright < least ? least : lights[i].bright;
    }
    for (int i = 0; i < 4; i++) {
        if (lights[i].bright < least)
            continue;
        float dx = -lights[i].x * (1.0f / 128.0f);
        float dy = -lights[i].y * (1.0f / 128.0f);
        Matrix44 flat;
        flat.m[0] = mat->m[0];
        flat.m[1] = mat->m[1];
        flat.m[2] = mat->m[2];
        flat.m[3] = 0.0f;
        flat.m[4] = mat->m[3];
        flat.m[5] = mat->m[4];
        flat.m[6] = mat->m[5];
        flat.m[7] = 0.0f;
        flat.m[8] = mat->m[6];
        flat.m[9] = mat->m[7];
        flat.m[10] = mat->m[8];
        flat.m[11] = 0.0f;
        flat.m[15] = 1.0f;
        flat.m[12] = 526336.0f;
        flat.m[13] = 526336.0f;
        flat.m[14] = 0.0f;
        flat.m[8] += dx * 0.3333333f;
        flat.m[9] += dy * 0.3333333f;
        matScale(&flat, inv * 1.5f);
        pk.openTag();
        pk.put(0x13000000);
        pk.put(0x04000300);
        pk.put(0x6C054300);
        pk.putMatrix(flat.m);
        pk.put(0x8000);
        pk.put(0x41AB4000);
        pk.put(0x5353);
        pk.put(0);
        pk.put(0x60014305);
        pk.putFloat(inv * 0.008f);
        int program = anim ? 44 : 46;
        pk.put(0x14000000 | program);
        pk.put(0x13000000);
        pk.align();
        pk.closeCnt();
        pk.openTag();
        pk.alignDirect();
        pk.openDirect();
        pk.openGif(0, 1);
        pk.setColor(0x80000000);
        pk.setReg(GS_PRIM, 0x206);
        setXYZ(pk, 0x7C00, 0x7C00, 0);
        setXYZ(pk, 0x8000, 0x8400, 0);
        setXYZ(pk, 0x8000, 0x7C00, 0);
        setXYZ(pk, 0x8400, 0x8400, 0);
        pk.setColor(0x80808080);
        pk.closeGif();
        pk.closeDirect();
        int *parts = (int *)((char *)m + m->shadowAt * 16);
        int size = *parts;
        pk.closeCnt();
        pk.ref(parts + 4, size);
        pk.openTag();
        pk.alignDirect();
        pk.openDirect();
        pk.openGif(0, 1);
        pk.setReg(GS_TEXFLUSH, 0);
        int bright = shadowLevel(lights[i].bright);
        pk.setColor(packColor(bright, bright, bright, 0x80));
        unsigned long *prim = (unsigned long *)pk.cur;
        pk.setReg(GS_PRIM, 0x54);
        float up = mat->m[11] - floor;
        Matrix44 view = worldViewMatrix;
        matTrans(&view, mat->m[9] + dx * up * 0.33333333f, mat->m[10] + dy * up * 0.33333333f, 0.0f);
        int visible = 1;
        Point3 out;
        // The four corners of the square, pulled 12 units towards the camera.
        {
            Point3 at(-half, -half, floor);
            at -= Point3(worldCameraMatrix.m[2], worldCameraMatrix.m[5], worldCameraMatrix.m[8]) * 12.0f;
            float depth = matTransform(&out, &view, &at);
            float q = 1.0f / (depth + 12.0f);
            pk.setST(q * 0.000001f, q * 0.000001f);
            pk.setColorQ(packColor(bright, bright, bright, 0x80), q);
            int sx = toFixed(out.x * q) + 0x8000;
            int sy = toFixed(out.y * q) + 0x8000;
            int sz = toFixed(out.z / depth);
            if (sz < 0 || sx < 0 || sx > 0xFFFF || sy < 0 || sy > 0xFFFF)
                visible = 0;
            setXYZ(pk, sx, sy, sz);
        }
        {
            Point3 at(-half, half, floor);
            at -= Point3(worldCameraMatrix.m[2], worldCameraMatrix.m[5], worldCameraMatrix.m[8]) * 12.0f;
            float depth = matTransform(&out, &view, &at);
            float q = 1.0f / (depth + 12.0f);
            pk.setST(q * 0.000001f, q * 0.999999f);
            pk.setColorQ(packColor(bright, bright, bright, 0x80), q);
            int sx = toFixed(out.x * q) + 0x8000;
            int sy = toFixed(out.y * q) + 0x8000;
            int sz = toFixed(out.z / depth);
            if (sz < 0 || sx < 0 || sx > 0xFFFF || sy < 0 || sy > 0xFFFF)
                visible = 0;
            setXYZ(pk, sx, sy, sz);
        }
        {
            Point3 at(half, -half, floor);
            at -= Point3(worldCameraMatrix.m[2], worldCameraMatrix.m[5], worldCameraMatrix.m[8]) * 12.0f;
            float depth = matTransform(&out, &view, &at);
            float q = 1.0f / (depth + 12.0f);
            pk.setST(q * 0.999999f, 0.000001f);          // sic: not times q
            pk.setColorQ(packColor(bright, bright, bright, 0x80), q);
            int sx = toFixed(out.x * q) + 0x8000;
            int sy = toFixed(out.y * q) + 0x8000;
            int sz = toFixed(out.z / depth);
            if (sz < 0 || sx < 0 || sx > 0xFFFF || sy < 0 || sy > 0xFFFF)
                visible = 0;
            setXYZ(pk, sx, sy, sz);
        }
        {
            Point3 at(half, half, floor);
            at -= Point3(worldCameraMatrix.m[2], worldCameraMatrix.m[5], worldCameraMatrix.m[8]) * 12.0f;
            float depth = matTransform(&out, &view, &at);
            float q = 1.0f / (depth + 12.0f);
            pk.setST(q * 0.999999f, q * 0.999999f);
            pk.setColorQ(packColor(bright, bright, bright, 0x80), q);
            int sx = toFixed(out.x * q) + 0x8000;
            int sy = toFixed(out.y * q) + 0x8000;
            int sz = toFixed(out.z / depth);
            if (sz < 0 || sx < 0 || sx > 0xFFFF || sy < 0 || sy > 0xFFFF)
                visible = 0;
            setXYZ(pk, sx, sy, sz);
        }
        if (!visible)
            *prim = 0x50;
        pk.closeGif();
        pk.closeDirect();
        pk.align();
        pk.closeCnt();
    }
    pk.openTag();
    pk.alignDirect();
    pk.openDirect();
    pk.openGif(0, 1);
    setFrame2(pk, engineDrawBufferStartAddress, 20, 2);
    pk.setTest2(1, 1, 1, 0, 0, 0, 1, 2);
    setTex(pk, 7, engineEnvTexAddress >> 8, 2, 0, 7, 7, 0, 0, 0, 0, 0, 1);
    pk.setDither(5, 7, 5, 7, 1, 3, 1, 3, 5, 7, 5, 7, 1, 3, 1, 3);
    pk.setReg(0x15, 0x61);                          // TEX1_2
    pk.setReg(0x19, 0x5800 | ((long)engineYOffset << 32));      // XYOFFSET_2
    pk.scissor2(0, engineScissory1, 1279, engineScissory2);
    pk.closeGif();
    pk.closeDirect();
    pk.align();
    pk.closeDma();
    static ResourceMap bigblank((char *)D_00463500, (char *)D_00463510);
    void *list = glistp;
    glistp = pk.end();
    return drawAddToList(list, bucket, (_texture *)bigblank.get(), 0, 16);
}

// Adds the halo passes of a glowing model (flag 0x20) to the packet: a state packet (GS
// settings for the halo blend, `flag` choosing the alpha test), then for each of the `n` halos (8 bytes each: RGBA
// colour, then the float size) a packet with its colour and size followed by the parts of the model at the first level
// of detail, and a closing state packet that puts the settings back.
void modelDrawHalo(Packet *p, _modelHeader *m, char flag, HaloDef *halos, int n)
{
    if (!(m->flags & 0x20))
        return;
    p->openTag();
    p->alignDirect();
    p->openDirect();
    p->openGif(0, 1);
    p->setReg(GS_PRMODECONT, 0);
    p->setReg(GS_PRMODE, 0x48);
    if (flag)
        p->setReg(GS_ALPHA, 0x48);
    else
        p->setReg(GS_ALPHA, 0x44);
    p->setReg(GS_TEST, 0x71001);
    p->closeGif();
    p->closeDirect();
    p->closeCnt();
    for (int i = 0; i < n; i++) {
        p->openTag();
        p->put(0x13000000);
        p->put(0x6002C000);
        p->put(1);
        p->putFloat(halos[i].size);
        p->put(0x6E01C002);
        p->putByte(halos[i].color[0]);
        p->putByte(halos[i].color[1]);
        p->putByte(halos[i].color[2]);
        p->putByte(halos[i].color[3]);
        p->put(0x1400002A);
        p->align();
        p->closeCnt();
        modelDrawCharacter(p, m, -1, 0);
    }
    p->openTag();
    p->put(0x13000000);
    p->put(0x6001C000);
    p->put(0);
    p->put(0x1400002A);
    p->alignDirect();
    p->openDirect();
    p->openGif(0, 1);
    p->setReg(GS_PRMODECONT, 1);
    p->setReg(GS_ALPHA, m->alpha);
    p->setReg(GS_TEST, 0x507F5);
    p->closeGif();
    p->closeDirect();
    p->align();
    p->closeCnt();
}

// `other` is not used: retail's frame has its 16 bytes (sp+16..31, right behind the copy of `at`) and nothing touches them. modelDraw has the same hole, and animLoadBoneMatricies.
// The model drawn with the 4x4 matrix `mat` (a scale of `scale` for the effect tables), showing the parts not in
// `hide`; the setup packet is built here, the bones of `anim` are loaded unless a draw record is given.
void modelDrawMatrix(_modelHeader *m, _texture *tex, int a, Point3 at, Matrix44 *mat, float scale, AnimationState *anim,
                     unsigned long hide, _drawRecord *rec)
{
    Packet other;
    Packet pk(glistp);
    pk.openTag();
    pk.put(0x11000000);
    pk.alignDirect();
    pk.direct(5);
    pk.openGif(0, 1);
    pk.setReg(GS_TEXFLUSH, 0);
    pk.setReg(GS_TEX0, 0);
    pk.setReg(GS_ALPHA, m->alpha);
    pk.setReg(GS_TEST, 0x507F5);
    pk.closeGif();
    pk.put(0x6C04C000);
    pk.putMatrix(mat->m);
    pk.put(0x04000000);
    pk.put(0x14000002);
    pk.put(0x6C03C000);
    float *f = (float *)pk.cur;
    pk.skip(48);
    pk.put(0x14000010);
    pk.put(0x6D058000);
    short *s = (short *)pk.cur;
    pk.skip(32);
    pk.putShort(0);
    pk.putShort(0);
    pk.putShort(0);
    pk.putShort(0);
    pk.put(0x14000024);
    s[0] = (short)(scale * 35.0f); s[1] = (short)(scale * 30.0f); s[2] = 0; s[3] = 0;f[0] = -0.156f; f[4] = -1.96f; f[8] = 0.36f; for (int i = 1; i < 4; i++) { s[i * 4] = 0; s[i * 4 + 1] = 0; s[i * 4 + 2] = 0; s[i * 4 + 3] = 0; f[i] = 0; f[4 + i] = 0; f[8 + i] = 0; }
    pk.align();
    pk.closeCnt();
    if (!anim) {
        pk.mscal(0x1400001E);
    } else {
        if (!rec)
            animLoadBoneMatricies(&pk, anim);
        pk.mscal(0x1400000C);
    }
    modelDrawCharacter(&pk, m, hide, 0);
    pk.endDma();
    void *list = glistp;
    glistp = pk.end();
    drawAddToList(list, a, tex, rec, 0);
}

// The model drawn as an effect: its
// matrix `mat` (times the character view matrix, with the translation pushed along the depth row by `scale`), the ambient
// light only, the parts not in `hide`, and a last small GIF packet that restores the state.
void modelDrawEffect(_modelHeader *m, _texture *tex, int a, Matrix34 *mat, float scale, AnimationState *anim,
                     unsigned long hide)
{
    Matrix44 view;
    Packet pk(glistp);
    matMul(&view, mat, (Matrix44 *)worldCharViewMatrix);
    view.m[2] += view.m[3] * scale * 4398046511104.0f;
    view.m[6] += view.m[7] * scale * 4398046511104.0f;
    view.m[10] += view.m[11] * scale * 4398046511104.0f;
    view.m[14] += view.m[15] * scale * 4398046511104.0f;
    pk.openTag();
    pk.put(0x11000000);
    pk.alignDirect();
    pk.direct(6);
    pk.openGif(0, 1);
    pk.setReg(GS_TEXFLUSH, 0);
    pk.setReg(GS_TEX0, 0);
    pk.setReg(GS_ALPHA, m->alpha);
    pk.setReg(GS_TEST, 0x51001);
    pk.setReg(GS_DTHE, 0);
    pk.closeGif();
    pk.put(0x6C04C000);
    pk.putMatrix(view.m);
    pk.put(0x14000002);
    lightSetupAmbientOnly(&pk);
    pk.align();
    pk.closeCnt();
    if (!anim) {
        pk.mscal(0x1400001E);
    } else {
        animLoadBoneMatricies(&pk, anim);
        pk.mscal(0x1400000C);
    }
    modelDrawCharacter(&pk, m, hide, 0);
    pk.openTag();
    pk.alignDirect();
    pk.direct(2);
    pk.openGif(0, 1);
    pk.setReg(GS_DTHE, 1);
    pk.closeGif();
    pk.closeDma();
    void *list = glistp;
    glistp = pk.end();
    drawAddToList(list, a, tex, 0, 0);
}

extern long long zwritesOff;        // the GS register word that turns z writes off
extern long long zwritesOn;
extern int engineScissory1;
extern int engineScissory2;

// `other` is not used: retail's frame has its 16 bytes (sp+16..31), as in modelDrawMatrix.
// The general model drawing: the model at `at` placed by `mat` (times
// the character view matrix), its halos and glow points, then the parts not in `hide` at level of detail `lod`; the
// per-model GS options in modelOption (1 no z writes, 2 position dither, 4 scissor rectangle, 8 and 0x20 alpha
// blending modes, 0x10 a flag word) are set around it.
_drawRecord *modelDraw(_modelHeader *m, _texture *tex, int a, Point3 at, Matrix34 *mat, AnimationState *anim,
                       unsigned long hide, _drawRecord *rec, int lod)
{
    Packet other;
    Matrix44 view;
    Packet pk(glistp);
    matMul(&view, mat, (Matrix44 *)worldCharViewMatrix);
    modelSetupCharacter(&pk, &view, &at, m, modelDrawFade);
    if (modelOption) {
        pk.openTag();
        pk.alignDirect();
        pk.openDirectGif(0, 1);
        if (modelOption & 1) {
            pk.setReg(GS_ZBUF, zwritesOff);
            pk.setReg(GS_ZBUF_2, zwritesOff);
        }
        if (modelOption & 0x28) {
            int atst = 1;
            int afail = 0;
            if (modelOption & 8) {
                atst = 0;
                afail = 2;
            }
            pk.setTest(1, atst, 1, afail, 0, 0, 1, (modelOption & 0x20) ? 1 : 2);
            pk.setTest2(1, atst, 1, afail, 0, 0, 1, (modelOption & 0x20) ? 1 : 2);
        }
        if (modelOption & 2)
            pk.setDither(0, 3, 0, 3, 2, 1, 2, 1, 0, 3, 0, 3, 2, 1, 2, 1);
        if (modelOption & 4) {
            pk.scissor(scx1, scy1, scx2, scy2);
            pk.scissor2(scx1, scy1, scx2, scy2);
        }
        if (modelOption & 0x10) {
            pk.setReg(GS_PRMODECONT, 0);
            pk.setReg(GS_PRMODE, 0x80);
        }
        pk.closeGif();
        pk.closeDirect();
        pk.closeCnt();
    }
    if (!anim) {
        pk.mscal(0x1400001E);
    } else {
        if (!rec)
            animLoadBoneMatricies(&pk, anim);
        pk.mscal(0x1400000C);
    }
    if ((m->flags & 0x20) && nmHalos > 0)
        modelDrawHalo(&pk, m, 1, halos, nmHalos);
    if (m->flags & 0x40)
        modelProcessGlows(m, anim, mat);
    modelDrawCharacter(&pk, m, hide, lod);
    if (modelOption) {
        pk.openTag();
        pk.put(0x11000000);
        pk.alignDirect();
        pk.openDirectGif(0, 1);
        if (modelOption & 1) {
            pk.setReg(GS_ZBUF, zwritesOn);
            pk.setReg(GS_ZBUF_2, zwritesOn);
        }
        if (modelOption & 0x28)
            pk.setReg(GS_TEST_2, 0x50013);
        if (modelOption & 2)
            pk.setDither(5, 7, 5, 7, 1, 3, 1, 3, 5, 7, 5, 7, 1, 3, 1, 3);
        if (modelOption & 4) {
            pk.scissor(0, engineScissory1, 0x4FF, engineScissory2);
            pk.scissor2(0, engineScissory1, 0x4FF, engineScissory2);
        }
        if (modelOption & 0x10)
            pk.setReg(GS_PRMODECONT, 1);
        pk.closeGif();
        pk.closeDirect();
        pk.closeCnt();
    }
    pk.endDma();
    void *list = glistp;
    glistp = pk.end();
    return drawAddToList(list, a, tex, rec, 0);
}

// The shadow points of a model: a 16-byte header with their number, then groups of 45 points, 16 bytes of VIF codes before each.
struct ModelShadowPoint {
    short x, y, z;              // 0x00: position in 1/16 units
    short size;                 // 0x06: its low byte is the bone's number * 4 as well
};

struct ModelShadow {
    int f00;
    int nmPoints;               // 0x04
    int f08, f0C;
};

static inline void setPoint(Point3 &p, float x, float y, float z)
{
    p.x = x;
    p.y = y;
    p.z = z;
}

static inline void matSet(Matrix33 *m, float a, float b, float c, float d, float e, float f, float g, float h, float i)
{
    m->m[0] = a;
    m->m[1] = b;
    m->m[2] = c;
    m->m[3] = d;
    m->m[4] = e;
    m->m[5] = f;
    m->m[6] = g;
    m->m[7] = h;
    m->m[8] = i;
}

// Where shadow point `n` of a character at `at` facing `heading` is, scaled by `scale`, with the pose of `anim`; `size` gets its size and
// `rot` the rotation of its bone.
void modelGetShadowPos(_modelHeader *m, AnimationState *anim, Point3 at, short heading, int n, Point3 *pos, float *size, Matrix33 *rot,
                       float scale)
{
    Point3 p;
    char *q = (char *)m + m->shadowAt * 16;
    int nm = ((ModelShadow *)q)->nmPoints;
    q += sizeof(ModelShadow);
    if (n >= nm) {
        p = Point3(0.0f, 0.0f, 0.0f);
        if (size)
            *size = 0.0f;
        if (rot)
            matIdent(rot);
    } else {
        q += 16;
        q += n * sizeof(ModelShadowPoint);
        q += n / 45 * 16;
        ModelShadowPoint *point = (ModelShadowPoint *)q;
        Matrix34 bone;
        if (anim)
            animGetBoneMatrix(anim, (unsigned char)point->size >> 2, &bone);
        else
            matIdent(&bone);
        p = Point3(point->x * 0.0625f, point->y * 0.0625f, point->z * 0.0625f);
        matTransform(&p, &bone, &p);
        if (size)
            *size = point->size * scale;
        if (rot) {
            matSet(rot, bone.m[0], bone.m[1], bone.m[2], bone.m[3], bone.m[4], bone.m[5], bone.m[6], bone.m[7], bone.m[8]);
            matPostRot(rot, 2, heading - 0x4000);
        }
    }
    int angle = heading - 0x4000;
    float c = icos(angle);
    float s = isin(angle);
    float x = -p.x;
    float y = p.y;
    p.x = x * c + y * s;
    p.y = x * s - y * c;
    p *= scale;
    p += at;
    *pos = p;
}

// The same with a matrix, for a model without bones.
void modelGetShadowPos(_modelHeader *m, Matrix34 *mat, int n, Point3 *pos, float *size)
{
    char *q = (char *)m + m->shadowAt * 16;
    int nm = ((ModelShadow *)q)->nmPoints;
    q += sizeof(ModelShadow);
    if (n >= nm) {
        Point3 zero;
        setPoint(zero, 0.0f, 0.0f, 0.0f);
        matTransform(pos, mat, &zero);
        *size = 0.0f;
    } else {
        q += 16;
        q += n * sizeof(ModelShadowPoint);
        q += n / 45 * 16;
        ModelShadowPoint *point = (ModelShadowPoint *)q;
        Point3 at;
        setPoint(at, point->x * 0.0625f, point->y * 0.0625f, point->z * 0.0625f);
        matTransform(pos, mat, &at);
        *size = point->size;
    }
}
