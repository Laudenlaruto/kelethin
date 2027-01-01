// Unit main/ParticleDef: particle systems, particles, trails and lightning.
#define PACKET_BUILDER         // Packet's member functions (light.h)
#define PARTICLE_BLOCKS        // particle.h
#include "../ptrint.h"
#include "world.h"
#include "particle.h"
#include "vec.h"
#include "body.h"           // Quat, makeQuaternion
#include "light.h"          // Packet

// The task that draws all particles from the camera's point of view.
void drawParticlesTask(void)
{
    P_DrawParticles(&worldCameraMatrix);
}

// Frees every particle system slot; handles restart at 1.
void initParticleSystems(void)
{
    for (int i = 0; i < 16; i++)
        PS[i].id = 0;
    psSequenceNm = 1;
}

// Makes the system with this handle the current one (if it still exists). The handle is tested through `PS[slot]` and the
// slot pointer is taken inside the `if` (as in the trail functions): that gives retail's copy of the handle and its
// branch-likely store.
void P_OpenParticleSystem(int id)
{
    if (id) {
        unsigned char slot = id;
        ParticleSystem *ps;
        if (PS[slot].id == id) {
            ps = &PS[slot];
            currentPS = ps;
        }
    }
}

// Goes back to the global system when the one being closed is the system with this handle.
void P_CloseParticleSystem(int id)
{
    if (id) {
        if (PS[(unsigned char)id].id == id)
            currentPS = &globalSystem;
    }
}

// Takes a free particle system slot and returns its handle (the sequence number above the slot number), or 0 when all 16
// are in use; the new system sits at the origin.
int P_CreateParticleSystem(void)
{
    int i = 0;
    while (i < 16 && PS[i].id != 0)
        i++;
    if (i == 16)
        return 0;
    PS[i].id = (psSequenceNm++ << 8) | i;
    matIdent(&PS[i].matrix);
    PS[i].f134 = 0;
    return PS[i].id;
}

// Moves a particle system.
void P_SetParticleSystemMatrix(int id, Matrix34 *m)
{
    if (id) {
        unsigned char slot = id;
        ParticleSystem *ps;
        if (PS[slot].id == id) {
            ps = &PS[slot];
            ps->matrix = *m;
        }
    }
}

// Tells the global system and every system in use that the frame counter wrapped.
void frameNumWrapped(void)
{
    frameNumWrappedPS(&globalSystem);
    for (int i = 0; i < 16; i++) {
        if (PS[i].id)
            frameNumWrappedPS(&PS[i]);
    }
}

// Advances the particles by one tick (unless they are paused or the game is): the particle clock (which wraps), the
// trails, the global system and every system in use; a system that stays empty for 31 ticks is deleted.
void P_Update(void)
{
    if (particlesPaused)
        return;
    if (!objectDrawEnable)
        return;
    if (gameIsPaused())
        return;
    int ticks = 1;
    do {
        P_FrameNum++;
        if ((short)P_FrameNum == -0x8000) {
            P_FrameNum = 0;
            frameNumWrapped();
        }
        if (!pushLevel)
            updateTrails();
        updatePS(&globalSystem);
        if (!cutMode) {
            for (int i = 0; i < 16; i++) {
                if (PS[i].id) {
                    if (!updatePS(&PS[i])) {
                        if (PS[i].f134++ >= 31)
                            P_DeleteParticleSystem(PS[i].id);
                    } else {
                        PS[i].f134 = 0;
                    }
                }
            }
        }
        ticks--;
    } while (ticks);
}

ParticleDef::ParticleDef()
{
    descNm = -1;
    alive = 0;
    setParticleDef(this, 0, 0, 0, 0, 0, 0, 0, 0, 1.0f, 1.0f, 0.0f, 3, 1, 1, 0);
}

ParticleDef::ParticleDef(int a, int b, int c, int d, int e, int f, int g, int h, float x, float y, float z, int i, int j,
                         int k, void (*fn)(void *))
{
    descNm = -1;
    alive = 0;
    setParticleDef(this, a, b, c, d, e, f, g, h, x, y, z, i, j, k, fn);
}

// Gives a list's blocks back.
static inline void freeList(ParticleList *l)
{
    if (l->first) {
        ParticleBlock *last = l->last;
        ParticleBlock *next = l->first;
        do {
            ParticleBlock *b = next;
            next = b->next;
            b->next = freeBlocks;
            freeBlocks = b;
        } while (freeBlocks != last);
    }
}

// Empties all of a system's lists.
static inline void emptyLists(ParticleSystem *ps)
{
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++)
            freeList(&ps->lists[i][j]);
    }
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            ps->lists[i][j].first = 0;
            ps->lists[i][j].last = 0;
            ps->lists[i][j].firstNm = 1;
            ps->lists[i][j].nextNm = 0x101;
        }
    }
}

// Frees a particle system: its blocks go back to the free list, its lists are emptied and the slot is released.
void P_DeleteParticleSystem(int id)
{
    if (id) {
        unsigned char slot = id;
        ParticleSystem *ps;
        if (PS[slot].id == id) {
            ps = &PS[slot];
            emptyLists(ps);
            ps->id = 0;
        }
    }
}

// Two emitters are equal when all their settings (the first 0x11 bytes) are.
int ParticleEmitterData::operator==(const ParticleEmitterData &o)
{
    return r == o.r && g == o.g && b == o.b && a == o.a && endR == o.endR && endG == o.endG && endB == o.endB &&
           endA == o.endA && size == o.size && endSize == o.endSize && gravity == o.gravity && lifeClass == o.lifeClass && behaviour == o.behaviour &&
           picture == o.picture;
}

// Queues a camera-facing sprite, drawn by drawSingleParticles (1024 at most). The stores are written with the 16-bit
// field last: the scheduler emits the last store of a run first.
void P_FaceSprite(Point3 p, float w, float h, int r, int g, int b, int a, _texture *tex, short s, int t)
{
    if (nmSingle != 0x400) {
        SingleParticle *e = &singleBuffer[nmSingle++];
        e->pos = p;
        e->lift = w;
        e->size = h;
        e->r = r;
        e->g = g;
        e->b = b;
        e->a = a;
        e->tex = tex;
        e->spriteFlags = t;
        e->angle = s;
    }
}

// Queues a line between two points, drawn by drawLines (128 at most per frame).
void P_Line(Point3 from, Point3 to, unsigned char r0, unsigned char g0, unsigned char b0, unsigned char a0,
            unsigned char r1, unsigned char g1, unsigned char b1, unsigned char a1, float width)
{
    if (nmLines != 128) {
        ParticleLine *l = &lineBuffer[nmLines++];
        l->from = from;
        l->to = to;
        l->fromColor[0] = r0;
        l->fromColor[1] = g0;
        l->fromColor[2] = b0;
        l->fromColor[3] = a0;
        l->toColor[0] = r1;
        l->toColor[1] = g1;
        l->toColor[2] = b1;
        l->toColor[3] = a1;
        l->width = width;
    }
}

// Takes a free trail slot and starts a trail in it: returns its handle (the sequence number above the slot number), or 0
// when all 64 are in use.
short P_StartTrail(int f406, int width, float seconds, int flags, int r, int g, int b, int a)
{
    int i;
    for (i = 0; i < 64; i++)
        if (!trails[i].id)
            break;
    if (i == 64)
        return 0;
    trails[i].r = r;
    trails[i].g = g;
    trails[i].b = b;
    trails[i].a = a;
    trails[i].lifetime = (int)(seconds * 60.0f);
    trails[i].id = (trailSequenceNm++ << 8) | i;
    trails[i].width = width >> 2;
    trails[i].f406 = f406;
    trails[i].flags = flags;
    trails[i].head = 0;
    trails[i].tail = 0;
    trails[i].age = 0;
    return trails[i].id;
}

// Ages the trails and drops the points that outlived the trail's lifetime from the tail of their ring; a trail whose ring
// empties is freed. A frozen trail (flag 1) is left alone.
void updateTrails(void)
{
    for (int n = 0; n < 64; n++) {
        Trail *t = &trails[n];
        if (!t->id)
            continue;
        if (t->flags & 1)
            continue;
        if (!(t->flags & 0x10))
            t->age++;
        if (t->flags & 2) {
            while (t->tail != t->head && t->age - t->points[t->tail].time >= t->lifetime)
                t->tail = (t->tail + 2) & 0x7F;
        } else {
            while (t->tail != t->head && t->age - t->points[t->tail].time >= t->lifetime)
                t->tail = (t->tail + 1) & 0x7F;
        }
        if (t->tail == t->head)
            t->id = 0;
    }
}

// Makes every trail and every lightning bolt free; handles restart at 1.
void initTrails(void)
{
    for (int i = 0; i < 64; i++)
        trails[i].id = 0;
    for (int i = 0; i < 20; i++)
        bolt[i].live = 0;
    trailSequenceNm = 1;
}

// Whether a descriptor slot is free.
int checkCanAllocDescriptor(void)
{
    int i = 0;
    while (i < 32 && descListMark[i] != -1)
        i++;
    return i != 32;
}

// Takes a free descriptor slot for the definition and copies the definition's descriptor part into it; 0 when none is free.
int allocDescriptor(ParticleDef *def)
{
    int i = 0;
    while (i < 32 && descListMark[i] != -1)
        i++;
    if (i == 32)
        return 0;
    descListMark[i] = 1;
    def->descNm = i;
    descList[i] = *(ParticleDesc *)&def->u0;
    return 1;
}

// The VIF code that unpacks `num` vectors of `vn` + 1 numbers (`vl` 1: 16 bits each) to `addr`.
static inline unsigned vifUnpack(int addr, int num, int vn, int vl)
{
    return addr | (num << 16) | (vl << 24) | (vn << 26) | 0x60000000;
}

// Starts the particle code: the circle table, the empty descriptor list, the blocks' DMA tags (every 32nd entry of a block
// starts a packet, alternating 0x240 and 0x80 quadwords; the last one ends it) and the two tasks.
void P_Init(void)
{
    int i;
    for (i = 0; i < 64; i++) {
        wigglyTab[i][0] = (int)(isin(i << 10) * 5.0f);
        wigglyTab[i][1] = (int)(icos(i << 10) * 5.0f);
    }
    nmSingle = 0;
    nmLines = 0;
    P_FrameNum = 0;
    for (i = 0; i < 32; i++)
        descListMark[i] = -1;
    allocDescriptor(&invisible);
    for (int b = 0; b < 128; b++) {
        Particle *p = blocks[b];
        int toggle = 0;
        for (int n = 0; n < 256; n++) {
            if ((n & 0x1F) == 0) {
                Packet pk(&p[n]);
                int qw = toggle ? 0x80 : 0x240;
                toggle ^= 1;
                *pk.cur++ = 0;
                *pk.cur++ = 0;
                *pk.cur++ = 0x04000000 | qw;
                *pk.cur++ = vifUnpack(qw, 0x3C, 3, 1);
            } else if ((n & 0x1F) == 0x1F) {
                Packet pk(&p[n]);
                *pk.cur++ = 0x14000018;
                *pk.cur++ = 0;
                *pk.cur++ = 0;
                *pk.cur++ = 0;
            } else {
                p[n].ref = 0;
            }
        }
    }
    P_Clear();
    initTrails();
    initParticleSystems();
    engineAddTask(P_Update, 0xF, (char *)D_00463E60, 2);
    engineAddTask(drawParticlesTask, 0x41, (char *)D_00463E70, 1);
}

// Whether the bolt with this handle exists and both its trails are still there.
int P_LightningIsLive(int id)
{
    unsigned char slot = id;
    Bolt *b;
    if (!id || bolt[slot].id != id)
        return 0;
    b = &bolt[slot];
    if (b->live && b->trailA && b->trailB)
        return 1;
    return 0;
}

extern int frameNm;

// Keeps a bolt alive for two more frames between two new end points, in a new alpha (and width unless negative).
void P_MoveLightning(int id, Point3 from, Point3 to, int alpha, int width)
{
    if (id) {
        unsigned char slot = id;
        Bolt *b;
        if (bolt[slot].id == id) {
            b = &bolt[slot];
            if (b->live) {
                if (b->trailA) {
                    if (b->trailB) {
                        b->endFrame = frameNm + 2;
                        b->from = from;
                        b->to = to;
                        b->trailA->a = alpha;
                        b->trailB->a = alpha;
                        if (width >= 0) {
                            b->trailA->width = width >> 2;
                            b->trailB->width = width >> 2;
                        }
                    }
                }
            }
        }
    }
}

extern int linePos;                 // the next point of the fractal line to move
extern unsigned int eRandState;

extern "C" int rand(void);

// Sets up the points of a fractal line (same recursion as moveFractalLine): each takes a random position within `amp` of
// the origin, a velocity towards another random point (the z velocity is measured from the point's y, as in retail), and
// a random timer.
void startFractalLine(Bolt *b, float amp, int depth)
{
    BoltSegment *s = &b->seg[linePos++];
    eRandState = eRandState * 0x19660D + 0x3C6EF35F;
    float rx = (int)(eRandState >> 16) * (1.0f / 65536.0f);
    s->pos.x = (rx + rx - 1.0f) * amp;
    eRandState = eRandState * 0x19660D + 0x3C6EF35F;
    float ry = (int)(eRandState >> 16) * (1.0f / 65536.0f);
    s->pos.y = (ry + ry - 1.0f) * amp;
    eRandState = eRandState * 0x19660D + 0x3C6EF35F;
    float rz = (int)(eRandState >> 16) * (1.0f / 65536.0f);
    s->pos.z = (rz + rz - 1.0f) * amp;
    eRandState = eRandState * 0x19660D + 0x3C6EF35F;
    float vx = (int)(eRandState >> 16) * (1.0f / 65536.0f);
    s->vel.x = ((vx + vx - 1.0f) * amp - s->pos.x) * 0.1f;
    eRandState = eRandState * 0x19660D + 0x3C6EF35F;
    float vy = (int)(eRandState >> 16) * (1.0f / 65536.0f);
    s->vel.y = ((vy + vy - 1.0f) * amp - s->pos.y) * 0.1f;
    eRandState = eRandState * 0x19660D + 0x3C6EF35F;
    float vz = (int)(eRandState >> 16) * (1.0f / 65536.0f);
    s->vel.z = ((vz + vz - 1.0f) * amp - s->pos.y) * 0.1f;
    s->timer = rand() & 7;
    if (depth) {
        float half = amp * 0.5f;
        startFractalLine(b, half, depth - 1);
        startFractalLine(b, half, depth - 1);
    }
}

extern int drawFrameNm;
extern char netTrueStep;

// Starts a lightning bolt between two points: a free bolt slot, two
// trails (colour `color`, packed r, g, b, a) both given the start point, a fractal line `depth` (at most 5) levels deep,
// and a handle (slot plus sequence number). Returns 0 when there is no slot or no trail left.
int P_StartLightning(Point3 from, Point3 to, int width, int depth, float amp, float jitter, unsigned int color)
{
    int i = 0;
    int r = color & 0xFF;
    int g = (color & 0xFF00) >> 8;
    int bl = (color >> 16) & 0xFF;
    int al = color >> 24;
    while (i < 20 && bolt[i].live)
        i++;
    if (i == 20)
        return 0;
    Bolt *b = &bolt[i];
    b->live = 1;
    int ta = P_StartTrail(0, width, 1.0f, 5, r, g, bl, al);
    if (!ta) {
        b->live = 0;
        return 0;
    }
    b->trailA = &trails[(unsigned char)ta];
    P_ExtendTrail(b->trailA->id, from);
    int tb = P_StartTrail(0, width, 1.0f, 5, r, g, bl, al);
    if (!tb) {
        P_DeleteTrail(b->trailA->id);
        b->trailA = 0;
        b->live = 0;
        return 0;
    }
    b->trailB = &trails[(unsigned char)tb];
    P_ExtendTrail(b->trailB->id, from);
    b->from = from;
    b->to = to;
    b->jitter = jitter;
    b->amp = amp;
    int maxDepth = 5;
    if (depth > maxDepth)
        depth = maxDepth;
    b->depth = depth;
    linePos = 0;
    startFractalLine(b, amp, b->depth);
    b->endFrame = frameNm + 10;
    if (netTrueStep)
        b->netStep = 1;
    else
        b->netStep = 0;
    b->id = i | (trailSequenceNm++ << 8);
    return b->id;
}

// Draws the fractal line between two points: the middle is the average of the ends, moved by the line's own point and by a
// random offset within `amp` (scaled by the bolt's jitter); it is added to one of the bolt's two trails (alternating by
// frame) and the two halves are drawn the same way `depth` levels down.
void drawFractalLine(Bolt *b, Point3 from, Point3 to, float amp, int depth)
{
    float mx = (from.x + to.x) * 0.5f, my = (from.y + to.y) * 0.5f, mz = (from.z + to.z) * 0.5f;
    BoltSegment *s = &b->seg[linePos++];
    eRandState = eRandState * 0x19660D + 0x3C6EF35F;
    float rx = (int)(eRandState >> 16) * (1.0f / 65536.0f);
    mx += s->pos.x;
    mx += (rx + rx - 1.0f) * amp * b->jitter;
    eRandState = eRandState * 0x19660D + 0x3C6EF35F;
    float ry = (int)(eRandState >> 16) * (1.0f / 65536.0f);
    my += s->pos.y;
    my += (ry + ry - 1.0f) * amp * b->jitter;
    eRandState = eRandState * 0x19660D + 0x3C6EF35F;
    float rz = (int)(eRandState >> 16) * (1.0f / 65536.0f);
    mz += s->pos.z;
    mz += (rz + rz - 1.0f) * amp * b->jitter;
    Point3 mid(mx, my, mz);
    if (depth)
        drawFractalLine(b, from, mid, amp * 0.5f, depth - 1);
    Trail *t = (drawFrameNm & 1) ? b->trailA : b->trailB;
    P_ExtendTrail(t->id, mid);
    t->age++;
    if (depth)
        drawFractalLine(b, mid, to, amp * 0.5f, depth - 1);
}

// Moves the points of a fractal line one frame (the line is a binary subdivision, so `depth` levels below this call
// move 2^depth points, `amp` halving at each level): a point advances by its velocity, and when its timer runs out it picks
// a new velocity towards a random point within `amp`, and a new timer.
void moveFractalLine(Bolt *b, float amp, int depth)
{
    BoltSegment *s = &b->seg[linePos++];
    s->pos.x += s->vel.x;
    s->pos.y += s->vel.y;
    s->pos.z += s->vel.z;
    if (s->timer-- <= 0) {
        eRandState = eRandState * 0x19660D + 0x3C6EF35F;
        float rx = (int)(eRandState >> 16) * (1.0f / 65536.0f);
        s->vel.x = ((rx + rx - 1.0f) * amp - s->pos.x) * 0.1f;
        eRandState = eRandState * 0x19660D + 0x3C6EF35F;
        float ry = (int)(eRandState >> 16) * (1.0f / 65536.0f);
        s->vel.y = ((ry + ry - 1.0f) * amp - s->pos.y) * 0.1f;
        eRandState = eRandState * 0x19660D + 0x3C6EF35F;
        float rz = (int)(eRandState >> 16) * (1.0f / 65536.0f);
        s->vel.z = ((rz + rz - 1.0f) * amp - s->pos.z) * 0.1f;
        eRandState = eRandState * 0x19660D + 0x3C6EF35F;
        s->timer = (eRandState >> 21) & 7;
    }
    if (depth) {
        float half = amp * 0.5f;
        moveFractalLine(b, half, depth - 1);
        moveFractalLine(b, half, depth - 1);
    }
}

// Frees the trails of a bolt and marks it dead.
void endLightning(void *p)
{
    Bolt *b = (Bolt *)p;
    if (b) {
        P_DeleteTrail(b->trailA->id);
        P_DeleteTrail(b->trailB->id);
        b->trailA = 0;
        b->trailB = 0;
        b->live = 0;
    }
}

// The trail functions test the handle through the slot pointer `t` and write through `trails[slot]` again: that is what
// gives retail's copy of the handle (`move a2,a0`) and of the slot pointer (`move v0,a3` before the `lh`). With several
// stores the copy is used for the stores here instead (P_SetTrailColor, P_HideTrail, P_ExtendTrail below).
// Sets the width of a trail (it is kept in quarters).
void P_SetTrailWidth(int id, int width)
{
    if (id) {
        unsigned char slot = id;
        Trail *t = &trails[slot];
        if (t->id == id)
            trails[slot].width = width >> 2;
    }
}

// Sets how long a trail lives, in seconds.
void P_SetTrailLifetime(int id, float seconds)
{
    if (id) {
        unsigned char slot = id;
        Trail *t = &trails[slot];
        if (t->id == id)
            trails[slot].lifetime = (int)(seconds * 60.0f);
    }
}

// Sets the color of a trail. (Functions with several stores test the handle through `trails[slot].id` and take the slot
// pointer inside the `if`: that gives retail's copies of the handle and the pointer; the stores are written in the order
// that comes out as retail's, the last one being emitted first.)
void P_SetTrailColor(int id, int r, int g, int b, int a)
{
    if (id) {
        unsigned char slot = id;
        Trail *t;
        if (trails[slot].id == id) {
            t = &trails[slot];
            t->r = r;
            t->g = g;
            t->b = b;
            t->a = a;
        }
    }
}

// Stops showing a trail without freeing it.
void P_HideTrail(int id)
{
    if (id) {
        unsigned char slot = id;
        Trail *t;
        if (trails[slot].id == id) {
            t = &trails[slot];
            t->head = 0;
            t->tail = 0;
            t->age = 0;
        }
    }
}

// Adds a point to a trail unless its ring has no room left (two free slots are kept).
void P_ExtendTrail(int id, Point3 p)
{
    if (id) {
        unsigned char slot = id;
        Trail *t;
        if (trails[slot].id == id) {
            t = &trails[slot];
            if (((t->head + 1) & 0x7F) != t->tail && ((t->head + 2) & 0x7F) != t->tail) {
                t->points[t->head].pos[0] = (int)(p.x + p.x);
                t->points[t->head].pos[1] = (int)(p.y + p.y);
                t->points[t->head].pos[2] = (int)(p.z + p.z);
                t->points[t->head].time = t->age + 1;
                t->head = (t->head + 1) & 0x7F;
            }
        }
    }
}

// With `short pos[3]` in TrailPoint the position stores fold their offsets into the displacement like retail's (separate
// x/y/z fields shared `base + 2/4/6` registers).
// Adds a pair of points to a swoosh trail (flag 2): the first at `a` with the usual time stamp, the second at `b` with the
// width of the swoosh (0..1 scaled to 255) in its time field.
void P_ExtendSwoosh(int id, Point3 a, Point3 b, float width)
{
    if (id) {
        unsigned char slot = id;
        Trail *t;
        if (trails[slot].id == id) {
            t = &trails[slot];
            if (((t->head + 1) & 0x7F) != t->tail && ((t->head + 2) & 0x7F) != t->tail) {
                t->points[t->head].pos[0] = (int)(a.x + a.x);
                t->points[t->head].pos[1] = (int)(a.y + a.y);
                t->points[t->head].pos[2] = (int)(a.z + a.z);
                t->points[t->head].time = t->age + 1;
                t->head = (t->head + 1) & 0x7F;
                t->points[t->head].pos[0] = (int)(b.x + b.x);
                t->points[t->head].pos[1] = (int)(b.y + b.y);
                t->points[t->head].pos[2] = (int)(b.z + b.z);
                t->points[t->head].time = (int)(width * 255.0f);
                t->head = (t->head + 1) & 0x7F;
            }
        }
    }
}

Point3 *quatTransform(Point3 *out, Quat *q, Point3 *v);

// Fills a swoosh trail with a sweep: two points `a` and `b` (relative to `center`) are turned about `axis` a little further
// at each of `steps` steps (at least 60), a pair of swoosh points being added at each.
void P_RevolveTrail(int id, Point3 center, Point3 axis, Point3 a, Point3 b, int steps)
{
    if (id) {
        unsigned char slot = id;
        Trail *t;
        if (trails[slot].id == id) {
            t = &trails[slot];
            int maxSteps = 60;
            steps = steps < maxSteps ? steps : maxSteps;
            t->head = 0;
            t->tail = 0;
            Quat q;
            t->age = 0;
            t->lifetime = steps;
            makeQuaternion(&q, 0x10000 / (steps - 2), axis.x, axis.y, axis.z);
            for (int n = 0; n < steps; n++) {
                Point3 p(a.x + center.x, a.y + center.y, a.z + center.z);
                Point3 r(b.x + center.x, b.y + center.y, b.z + center.z);
                P_ExtendSwoosh(id, p, r, 1.0f);
                quatTransform(&a, &q, &a);
                quatTransform(&b, &q, &b);
                t->age++;
            }
        }
    }
}

static inline int minInt(int a, int b) { return a < b ? a : b; }

// The squared distance between a and b.
static inline float distanceSq(const Point3 &a, const Point3 &b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

// 84/268 aligned, 0x440 vs retail's 0x418. Retail builds each cross product in a temporary Point3 (sp+0x60, sp+0x80) and copies
// it by value into the basis vector, normalises it in place through a pointer (x) and the frame (y, z), and passes the unit
// vector to the second cross product as a by-value copy; ours folds the temporaries. Fills a trail with a circle of `radius` around `center`, in the plane
// perpendicular to `axis`, in `steps` steps (at most 120): the two in-plane directions come from crossing the axis with the
// x axis (the z axis when the axis is the x axis), the point of each step is center + u cos + v sin.
// The cross product of a and b.
static inline void cross(Point3 *out, const Point3 &a, const Point3 &b)
{
    Point3 r;
    r.x = a.y * b.z - a.z * b.y;
    r.y = a.z * b.x - a.x * b.z;
    r.z = a.x * b.y - a.y * b.x;
    *out = r;
}

// Scales a to length 1.
static inline Point3 normalize(Point3 &a)
{
    a *= 1.0f / __builtin_sqrtf(a.x * a.x + a.y * a.y + a.z * a.z);
    return a;
}


// Fills a trail with a circle of `radius` around `center`, perpendicular to `axis`, in `steps` steps (at most 120).
void P_CircleTrail(int id, Point3 center, Point3 axis, float radius, int steps)
{
    if (id) {
        unsigned char slot = id;
        Trail *t;
        if (trails[slot].id == id) {
            t = &trails[slot];
            Point3 u, v;
            t->head = 0;
            Point3 ref(1.0f, 0.0f, 0.0f);
            steps = minInt(steps, 120);
            t->tail = 0;
            t->age = 0;
            if (distanceSq(axis, ref) < 0.001f)
                ref = Point3(0.0f, 0.0f, 1.0f);
            short angle = 0;
            int step = 0xFFFF / steps;
            cross(&u, axis, ref);
            normalize(u);
            cross(&v, u, axis);
            normalize(v);
            u *= radius;
            v *= radius;
            for (int n = 0; n < steps; n++) {
                Point3 p = center + u * icos(angle) + v * isin(angle);
                P_ExtendTrail(t->id, p);
                angle += step;
                t->age++;
            }
        }
    }
}

// Frees a trail.
void P_DeleteTrail(int id)
{
    if (id) {
        unsigned char slot = id;
        Trail *t = &trails[slot];
        if (t->id == id)
            trails[slot].id = 0;
    }
}

extern "C" int memcmp(const void *a, const void *b, __SIZE_TYPE__ n);
extern int lifeTimes[4];            // the age at which the particles of each list die
extern const char D_00463E80[];     // "particle.cc"
extern const char D_00463E90[];     // "!terminateCallBackIn"
void __assert(const char *file, unsigned int line, const char *expr, int value);

// The assert's last argument: retail passes $ra itself (`move a3,ra` at 0x180898), where __builtin_return_address(0)
// loads the saved copy. getRa() is the debug macro of soundInit and objectCheck (tools/fakematch_exceptions.txt).
// Fills a particle definition: x, y and z are the size at the start, the
// size at the end and a scale; (a b c d) is the colour at birth and (e f g h) the colour at death; i is the life-time class
// (0..3), j the behaviour (0..3: 2 = size moves from x to y, 3 = the colour is not offset into the float range) and k picks
// the sprite cell in the 16 x 16 texture sheet. A terminate callback is not allowed (assert).
static inline int getRa()
{
    int ret;
#ifdef FAYDARK_PC
    ret = 0;                    // PC64: the caller's address, which only the message shows
#else
    asm volatile("move %0, $31" : "=r"(ret));
#endif
    return ret;
}

void setParticleDef(ParticleDef *def, int a, int b, int c, int d, int e, int f, int g, int h, float x, float y, float z,
                    int i, int j, int k, void (*fn)(void *))
{
    if (fn)
        __assert(D_00463E80, 0x1F6, D_00463E90, getRa());
    if (i < 0)
        i = 0;
    if (j < 0)
        j = 0;
    if (i >= 4)
        i = 3;
    if (j >= 4)
        j = 3;
    float zs = z * (1.0f / 256.0f);
    float life = 1.0f / lifeTimes[i];
    x *= 100.0f;
    y *= 100.0f;
    def->kind = ((j * 4 + i) << 4) >> 4;
    def->terminate = fn;
    def->gravity = zs;
    if (j == 2) {
        *(float *)&def->u0 = zs;
        def->sizeStep = x * 0.01f;
    } else {
        int cx = (k & 0xF) << 5;
        int cy = (k >> 4) << 5;
        def->u0 = (cx + 1) << 4;
        def->v0 = (cy + 1) << 4;
        def->u1 = (cx + 0x1F) << 4;
        def->v1 = (cy + 0x1F) << 4;
        def->sizeStep = (y - x) * life;
    }
    def->self = def;
    def->size = x;
    if (j == 3) {
        def->colorStart[0] = a;
        def->colorStart[1] = b;
        def->colorStart[2] = c;
        def->colorStart[3] = d;
    } else {
        def->colorStart[0] = a + 8388608.0f;
        def->colorStart[1] = b + 8388608.0f;
        def->colorStart[2] = c + 8388608.0f;
        def->colorStart[3] = d + 8388608.0f;
    }
    def->colorStep[0] = (e - a) * life;
    def->colorStep[1] = (f - b) * life;
    def->colorStep[2] = (g - c) * life;
    def->colorStep[3] = (h - d) * life;
}

// P_UpdateParticleType lives in isolated.cpp (its descriptor block copy ICEs cc1plus depending on the text before it).

// Drops every particle: the descriptors in use are released, the blocks of the global system and of every system in use go
// back to the free list, and the free list is rebuilt as the chain of all 128 blocks.
void P_Clear(void)
{
    if (pushLevel)
        P_Pop();
    for (int i = 1; i < 32; i++) {
        if (descListMark[i] != -1) {
            ParticleDef *d = descList[i].self;
            d->alive = 0;
            d->descNm = -1;
            descListMark[i] = -1;
        }
    }
    nmSingle = 0;
    nmLines = 0;
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++)
            freeList(&globalSystem.lists[i][j]);
    }
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            globalSystem.lists[i][j].first = 0;
            globalSystem.lists[i][j].last = 0;
            globalSystem.lists[i][j].firstNm = 1;
            globalSystem.lists[i][j].nextNm = 0x101;
        }
    }
    for (int s = 0; s < 16; s++) {
        if (PS[s].id)
            emptyLists(&PS[s]);
    }
    freeBlocks = blockList;
    for (int i = 0; i < 127; i++)
        blockList[i].next = &blockList[i + 1];
    blockList[127].next = 0;
    initTrails();
    initParticleSystems();
}

// Adds a particle of a type to the open system: the list of its kind
// gets a block from the free list when it is empty (list.f0C == 0x101), the particle takes the next slot of the last
// block (slot 31 of each 32 holds the link, so it is skipped), and the type's use count goes up (a type being used for the
// first time takes a descriptor). A positive `life` backdates the particle by that many seconds: its start is moved back
// along its velocity with the type's gravity applied over that time.
void P_AddParticle(ParticleDef *def, Point3 *at, Point3 *vel, float life)
{
    ParticleList *list = &currentPS->lists[0][0] + def->kind;
    if (!def->alive && !checkCanAllocDescriptor())
        return;
    if (list->nextNm == 0x101) {
        if (!freeBlocks)
            return;
        if (list->last)
            list->last->next = freeBlocks;
        list->last = freeBlocks;
        ParticleBlock *b = freeBlocks;
        freeBlocks = b->next;
        if (!list->first)
            list->first = b;
        list->nextNm = 1;
    }
    if (!def->alive)
        allocDescriptor(def);
    Particle *page = blocks[list->last - blockList];
    Particle *p = &page[list->nextNm++];
    if ((list->nextNm & 0x1F) == 0x1F)
        list->nextNm += 2;
    def->alive++;
    p->ref = def->descNm << 2;
    Point3 v = *vel;
    if (life > 0.0f) {
        int age = (int)(life * 60.0f);
        float t = age * 0.0625f;
        p->time = P_FrameNum - age;
        float vz = v.z - (age * 32) * def->gravity;
        Point3 start(at->x - v.x * t, at->y - v.y * t, at->z - vz * t - def->gravity * age * age);
        p->x = (int)start.x;
        p->y = (int)start.y;
        p->z = (int)start.z;
        p->vx = (int)(v.x * 256.0f);
        p->vy = (int)(v.y * 256.0f);
        p->vz = (int)(vz * 256.0f);
    } else {
        p->time = P_FrameNum;
        p->x = (int)at->x;
        p->y = (int)at->y;
        p->z = (int)at->z;
        p->vx = (int)(v.x * 256.0f);
        p->vy = (int)(v.y * 256.0f);
        p->vz = (int)(v.z * 256.0f);
    }
}

// The part of a kept definition from 8 on; retail reads the pointer as a member of it (at 8 + 0x10).
// From the place of a block's link in blockList to that of its 0x1000 bytes in blocks.
#ifndef FAYDARK_PC
#define BLOCK_SHIFT 10
#else
#define BLOCK_SHIFT 9
#endif

struct ParticleDescInfo {
    char pad00[0x10];
    ParticleDef *def;
};

// Kills the particles whose time has come in each list of the system (calling the type's terminate hook and releasing
// the type when its last particle goes); blocks that were emptied go back to the free list. Non-zero while any
// particle is still waiting in a list.
int updatePS(ParticleSystem *ps)
{
    int result = 0;
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            ParticleList *l = &ps->lists[i][j];
            ParticleBlock *first = l->first;
            if (!first)
                continue;
            ParticleBlock *n = first;
            ParticleBlock *end = l->last;
            int idx = l->firstNm;
            int limit = l->nextNm;
            char *base = ((char *)blocks) + (((char *)n - (char *)blockList) << BLOCK_SHIFT);
            int off = lifeTimes[j];
            while (!(n == end && idx == limit)) {
                Particle *p = (Particle *)(base + idx * 16);
                result = 1;
                if (!(p->time + off < (short)P_FrameNum))
                    break;
                ParticleDef *def = descList[(short)p->ref >> 2].self;
                if (def->terminate)
                    def->terminate(p);
                p->ref = 0;
                if (--def->alive == 0) {
                    descListMark[def->descNm] = -1;
                    def->descNm = -1;
                }
                idx++;
                if ((idx & 0x1F) == 0x1F) {
                    if (idx == 0xFF && n != end) {
                        ParticleBlock *c = n;
                        n = n->next;
                        idx = 1;
                        c->next = freeBlocks;
                        freeBlocks = c;
                        base = ((char *)blocks) + (((char *)n - (char *)blockList) << BLOCK_SHIFT);
                        continue;
                    }
                    idx += 2;
                }
            }
            l->first = n;
            l->firstNm = idx;
            if (n == l->last && idx == l->nextNm) {
                n->next = freeBlocks;
                l->firstNm = 1;
                l->nextNm = 0x101;
                freeBlocks = l->first;
                l->first = 0;
                l->last = 0;
            }
        }
    }
    return result;
}

void frameNumWrappedPS(ParticleSystem *ps)
{
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            ParticleList *l = &ps->lists[i][j];
            if (!l->first)
                continue;
            ParticleBlock *n = l->first;
            ParticleBlock *end = l->last;
            int idx = l->firstNm;
            int limit = l->nextNm;
            Particle *page = blocks[n - blockList];
            while (n != end || idx != limit) {
                Particle *p = &page[idx++];
                p->time -= 0x8000;
                if ((idx & 0x1F) == 0x1F) {
                    if (idx == 0xFF) {
                        if (n == end)
                            break;
                        n = n->next;
                        idx = 1;
                        page = blocks[n - blockList];
                    } else {
                        idx += 2;
                    }
                }
            }
        }
    }
}


typedef unsigned long long u64;

// The VIF code that unpacks `num` vectors (vn, vl: their format) to `addr`.
static inline unsigned unpackCode(int addr, int num, int vn, int vl)
{
    unsigned code = 0x60000000 | addr;
    code |= (num << 16) | (vl << 24);
    code |= vn << 26;
    return code;
}

// Queues the particles of one system for drawing: for each of the 3 kinds a DIRECT packet that sets the blend mode (or a FLUSH), then one DMA REF
// tag per block of each of the 4 lists (from the first live slice of 32 particles to the last), then for the last, half full slice zeros to fill it up,
// and the call of the particle program.
void drawPS(Packet &pk, ParticleSystem *ps)
{
    for (int kind = 0; kind < 3; kind++) {
        switch (kind) {
        case 1:
            pk.openTag();
            pk.put(0x11000000);
            pk.alignDirect();
            pk.direct(2);
            pk.openGif(0, 1);
            pk.setReg(GS_ALPHA, 72);
            pk.closeGif();
            pk.closeCnt();
            break;
        case 0:
            pk.openTag();
            pk.put(0x11000000);
            pk.alignDirect();
            pk.direct(2);
            pk.openGif(0, 1);
            pk.setReg(GS_ALPHA, 68);
            pk.closeGif();
            pk.closeCnt();
            break;
        case 2:
            pk.openTag();
            pk.put(0x14000022);
            pk.put(0x11000000);
            pk.closeCnt();
            break;
        }
        for (int j = 0; j < 4; j++) {
            ParticleList *l = &ps->lists[kind][j];
            if (!l->first)
                continue;
            ParticleBlock *first = l->first;
            int to = l->nextNm;
            ParticleBlock *last = l->last;
            int from = l->firstNm;
            ParticleBlock *b = first;
            while (1) {
                int start = 0;
                if (b == first)
                    start = from;
                start &= ~31;
                int end;
                if (b == last) {
                    end = (to + 30) & ~31;
                    end--;
                } else {
                    end = 256;
                }
                pk.ref(&blocks[b - blockList][start], end - start);
                if (b == last)
                    break;
                b = b->next;
            }
            pk.openTag();
            int left = 31 - (to & 31);
            if (left < 30) {
                int addr = (((to - 2) >> 5) & 1 ? 0x80 : 0x240) + (30 - left) * 2;
                pk.put(unpackCode(addr, left * 2, 3, 2));
                for (int n = 0; n < left * 2; n++)
                    pk.put(0);
            }
            pk.put(0x14000017);
            pk.put(0x11000000);
            pk.align();
            pk.closeCnt();
        }
    }
}

// The spline drafts sit at the end of the file: text added before the other drafts changes how they compile (the symbol
// hashing note in docs/decompiling.md), and setParticleDef/P_Clear/updatePS are close to matching.

// A point times a factor; takes the point by value, as the spline code of retail does (it copies each operand).
static inline Point3 scaled(Point3 v, float s) { return Point3(v.x * s, v.y * s, v.z * s); }

// Fills a trail with a Catmull-Rom spline through `n` points, `total` steps in all (stepsPer per segment); the
// first segment starts at `startFrac` of its length and the last stops at `endFrac`. The tangent at an end point is zero.
void P_SplineTrail(int id, Point3 *pts, int n, float startFrac, float endFrac, int total)
{
    if (id) {
        unsigned char slot = id;
        Trail *t;
        if (trails[slot].id == id) {
            t = &trails[slot];
            int segs = n - 1;
            t->head = 0;
            int stepsPer = total / segs;
            t->tail = 0;
            t->age = 0;
            float dt = 1.0f / (float)stepsPer;
            t->lifetime = stepsPer * segs;
            for (int i = 0; i < segs; i++) {
                int first = 0;
                int last = stepsPer;
                Point3 m0;
                if (i > 0) {
                    m0 = ((pts[i] - pts[i - 1]) + (pts[i + 1] - pts[i])) * 0.5f;
                } else {
                    m0 = Point3(0.0f, 0.0f, 0.0f);
                    first = (int)(startFrac * (float)stepsPer);
                }
                Point3 m1;
                if (i < n - 2) {
                    m1 = ((pts[i + 2] - pts[i + 1]) + (pts[i + 1] - pts[i])) * 0.5f;
                } else {
                    m1 = Point3(0.0f, 0.0f, 0.0f);
                    last = (int)(endFrac * (float)stepsPer);
                }
                Point3 p0 = pts[i];
                Point3 p1 = pts[i + 1];
                for (int j = first; j < last; j++) {
                    float s = dt * (float)j;
                    float s2 = s * s;
                    float s3 = s2 * s;
                    Point3 pos = scaled(p0, 2.0f * s3 - 3.0f * s2 + 1.0f) + scaled(p1, -2.0f * s3 + 3.0f * s2) +
                                 scaled(m0, s3 - 2.0f * s2 + s) + scaled(m1, s3 - s2);
                    P_ExtendTrail(t->id, pos);
                    t->age++;
                }
            }
        }
    }
}

// minF and maxF in assembly, as in camera.cpp: retail has the constants first (`max.s f10,f2,f12` at 0x182adc,
// `min.s f10,f0,f10` at 0x182ae0), a minimum in C++ puts them second.
// The point (`pos`) and the tangent (`tangent`, either may be null) of a Catmull-Rom spline through `n` points at
// `t` in [0, 1] along the whole spline: the same Hermite basis as P_SplineTrail, and its derivative for the tangent.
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

void P_GetSplineTrailPos(Point3 *pts, int n, float t, Point3 *pos, Point3 *tangent)
{
    float s = maxF(0.0f, t);
    s = minF(1.0f, s);
    s *= n - 1;
    int i = (int)s;
    s -= i;
    Point3 m0;
    if (i > 0)
        m0 = ((pts[i] - pts[i - 1]) + (pts[i + 1] - pts[i])) * 0.5f;
    else
        m0 = Point3(0.0f, 0.0f, 0.0f);
    Point3 m1;
    if (i < n - 2)
        m1 = ((pts[i + 2] - pts[i + 1]) + (pts[i + 1] - pts[i])) * 0.5f;
    else
        m1 = Point3(0.0f, 0.0f, 0.0f);
    Point3 p0 = pts[i];
    Point3 p1 = pts[i + 1];
    float s2 = s * s;
    float s3 = s2 * s;
    if (pos)
        *pos = scaled(p0, 2.0f * s3 - 3.0f * s2 + 1.0f) + scaled(p1, -2.0f * s3 + 3.0f * s2) +
               scaled(m0, s3 - 2.0f * s2 + s) + scaled(m1, s3 - s2);
    if (tangent)
        *tangent = scaled(p0, 6.0f * s2 - 6.0f * s) + scaled(p1, -6.0f * s2 + 6.0f * s) +
                   scaled(m0, 3.0f * s2 - 4.0f * s + 1.0f) + scaled(m1, 3.0f * s2 - 2.0f * s);
}

extern unsigned long long *glistp;
void drawAddToList(void *list, int slot, _texture *tex, struct _drawRecord *rec, int flags);

// Opens a GIF tag for register writes that also sets the primitive (PRE, PRIM).
static inline void openGifPrim(Packet &pk, int nloop, int eop, int prim)
{
    ((unsigned long *)pk.cur)[0] = (1UL << 60) | ((unsigned long)prim << 47) | (1UL << 46) | ((unsigned long)eop << 15) | nloop;
    ((unsigned long *)pk.cur)[1] = 0xE;
    pk.gif = pk.cur;
    pk.cur += 4;
}

static inline unsigned rgba(unsigned char r, unsigned char g, unsigned char b, unsigned char a)
{
    return (long)r | ((long)g << 8) | ((long)b << 16) | ((long)a << 24);
}

// XYZ2: a vertex in 12.4.
static inline void putPoint(Packet &pk, int x, int y, int z) { pk.setReg(GS_XYZ2, x | ((long)y << 16) | ((long)z << 32)); }

// Draws the lightning bolts (each frame its fractal line goes into the two trails of the bolt, with a random seed of its own) and then all trails: the
// VU program and the GS state, then per trail its colours and texture strip and its points in pieces of up to 32, one MSCAL each.
extern ResourceMap trailTexture;
extern int trueNetFrameNm;
extern float trailUV[10] asm("uvtab.888");
extern char vu1mapend[];        // the trails' VU program starts where the map's ends
extern char vu1swooshend[];
void endLightning(void *b);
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
static inline int minI(int a, int b) { return a < b ? a : b; }
static inline void putTag(Packet &pk, int nloop, int eop, unsigned hi, unsigned regs, unsigned last) { pk.put(nloop | (eop << 15)); pk.put(hi); pk.put(regs); pk.put(last); }
static inline void mscalInt(Packet &pk, int code) { pk.tag = pk.cur; ((unsigned long *)pk.cur)[0] = 0x10000000; ((unsigned long *)pk.cur)[1] = code; pk.cur += 4; }
static inline void closeState(Packet &pk, unsigned *q) { *(unsigned long *)pk.gif |= (((unsigned long *)pk.cur - (unsigned long *)pk.gif) - 2) >> 1; *q = 0x50000000 | (((char *)pk.cur - (char *)q - 4) >> 4); unsigned char *c = (unsigned char *)pk.cur; pk.vif = (int *)q; while ((ptrint)c & 0xF) *c++ = 0; pk.cur = (unsigned *)c; }
static inline unsigned *startDirect(Packet &pk) { unsigned *q = pk.cur; pk.cur = q + 1; return q; }
static inline int loadProgram(Packet &pk, char *end, char *start)
{
    int size = (end - start + 15) >> 4 << 4;
    int at = (0x4000 - size) >> 3;
    setRef(pk, start, size >> 4);
    setCodes(pk, 0, at | 0x4A000000 | ((size >> 3) << 16));
    return at;
}
void drawTrails()
{
    for (int i = 0; i < 20; i++) {
        Bolt *b = &bolt[i];
        if (!b->live)
            continue;
        int now = frameNm;
        if (b->netStep)
            now = trueNetFrameNm;
        if (now > b->endFrame) {
            endLightning(b);
            continue;
        }
        linePos = 0;
        if (!gameIsPaused())
            moveFractalLine(b, b->amp, b->depth);
        linePos = 0;
        b->trailA->tail = b->trailA->head = 0;
        b->trailB->tail = b->trailB->head = 0;
        b->trailA->age = 0;
        b->trailB->age = 0;
        unsigned saved = eRandState;
        eRandState = frameNm * 553 + i * 1011;
        drawFractalLine(b, b->from, b->to, 1.0f, b->depth);
        eRandState = saved;
    }
    Packet pk(glistp);
    pk.openTag();
    pk.put(0x11000000);
    pk.alignDirect();
    unsigned *direct = startDirect(pk);
    pk.openGif(0, 1);
    pk.setReg(GS_TEXFLUSH, 0);
    pk.setReg(GS_TEX0, 0);
    pk.setReg(GS_TEX1, 0x61);
    pk.setReg(GS_CLAMP, 0x08000020000AL);
    pk.setReg(GS_TEST, 0x71001);
    pk.setReg(GS_DTHE, 0);
    closeState(pk, direct);
    pk.closeCnt();
    int program = loadProgram(pk, vu1swooshend, vu1mapend);
    int buffer = 0;
    for (int i = 0; i < 64; i++) {
        Trail *t = &trails[i];
        if (!t->id)
            continue;
        if (t->tail == t->head)
            continue;
        pk.openTag();
        pk.put(0);
        pk.put(0);
        pk.put(0);
        pk.put(0x6C060000);
        if (t->flags & 2) {
            pk.put(0x801E);
            pk.put(0x50AE4000);
            pk.put(0x43431);
            pk.put(0);
        } else {
            pk.put(0x801E);
            pk.put(0x40AA4000);
            pk.put(0x4343);
            pk.put(0);
        }
        pk.put(1);
        pk.put(0x20000000);
        pk.put(0xE1);
        pk.put(0);
        pk.cur--;
        pk.putFloat(trailUV[t->f406 + 1] - trailUV[t->f406] - 1.0f);
        pk.put(t->r);
        pk.put(t->g);
        pk.put(t->b);
        pk.put(t->a);
        if (t->flags & 8)
            pk.setReg(GS_ALPHA, 9);
        else if (t->flags & 4)
            pk.setReg(GS_ALPHA, 72);
        else
            pk.setReg(GS_ALPHA, 68);
        float base = 524288.0f;
        pk.putFloat(base);
        pk.putFloat(trailUV[t->f406] + 524288.5f);
        pk.putFloat(128.0f / t->lifetime);
        pk.putFloat(t->width * 40);
        pk.put(0);
        pk.put(0);
        pk.put((t->tail & 1) + 1);
        pk.putFloat(t->age);
        pk.put(0x14000028);
        pk.align();
        pk.closeCnt();
        int tail = t->tail & 0xFE;
        int n = (t->head - tail) & 0x7F;
        while (n > 0) {
            int c = n > 32 ? 32 : n;
            if (c > 128 - tail)
                c = 128 - tail;
            int num = (c + 1) & ~1;
            int at = 128 - c + buffer;
            setRef(pk, &t->points[tail], num * 8 >> 4);
            setCodes(pk, 0x04000000 | at, unpackCode(at, num, 3, 1));
            buffer ^= 0x200;
            if (t->flags & 2) {
                mscalInt(pk, program | 0x14000000);
            } else {
                mscalInt(pk, 0x14000026);
            }
            tail = (tail + c) & 0x7F;
            n -= c;
        }
    }
    pk.openTag();
    pk.put(0x10000000);
    pk.alignDirect();
    unsigned *direct2 = startDirect(pk);
    pk.openGif(0, 1);
    pk.setReg(GS_CLAMP, 0);
    pk.setReg(GS_DTHE, 1);
    closeState(pk, direct2);
    pk.closeDma();
    unsigned long long *list = glistp;
    glistp = (unsigned long long *)pk.end();
    drawAddToList(list, 4, (_texture *)trailTexture.get(), 0, 0);
}

extern "C" int abs(int);
void matRot(Matrix34 *m, int axis, short angle);

// A random number, 0..0xFFFF, and one between -0.5 and 0.5.
static inline unsigned short rand16()
{
    eRandState = eRandState * 0x19660D + 0x3C6EF35F;
    return eRandState >> 16;
}
static inline float randomHalf() { return rand16() * (1.0f / 65536.0f) - 0.5f; }

static inline void setLength1(Point3 &v) { v *= 1.0f / sqrtf(v.x * v.x + v.y * v.y + v.z * v.z); }

// Runs one emitter placed in the world for a frame: switches it on or off when its time is up, then starts its particles, each at a random place in
// the emitter's box (turned by the emitter's own angles and by `heading`, mirrored as the flags say) with a random part of its spread in the velocity.
void drawParticleEmitter(Point3 at, ParticleDef *def, ParticleEmitterData *d, int frame, short heading, bool flipX, bool flipY, bool swapXY)
{
    int n = 1;
    if (d->rate > 0)
        n = d->rate;
    else if (d->rate == 0)
        n = 0;
    else if (frame % abs(d->rate))
        return;
    if (d->nextChange < frame) {
        if (d->onTime == 0)
            d->on = 1;
        else {
            if (d->on)
                d->nextChange = (int)((frame + d->offTime) + randomHalf() * d->offTime);
            else
                d->nextChange = (int)((frame + d->onTime) + randomHalf() * d->onTime);
            d->on = !d->on;
        }
    }
    if (!d->on)
        return;
    for (int i = 0; i < n; i++) {
        Point3 off(randomHalf() * d->sx, randomHalf() * d->sy, randomHalf() * d->sz);
        Matrix34 rot;
        matIdent(&rot);
        matRot(&rot, 2, heading + d->yaw);
        matRot(&rot, 1, d->pitch);
        matTransform(&off, &rot, &off);
        off.x += d->dx * icos(heading) + d->dy * isin(heading);
        off.y += d->dx * -isin(heading) + d->dy * icos(heading);
        off.z += d->dz;
        if (flipX)
            off.x = -off.x;
        if (flipY)
            off.y = -off.y;
        if (swapXY) {
            float t = off.x;
            off.x = off.y;
            off.y = t;
        }
        off += at;
        Point3 vel(d->vx, d->vy, d->vz);
        Point3 dir = vel;
        setLength1(dir);
        vel += dir * randomHalf() * d->speedSpread;
        Matrix34 spread;
        matIdent(&spread);
        matRot(&spread, 2, (short)rand16());
        matRot(&spread, 1, (short)(int)(rand16() * (1.0f / 65536.0f) * d->angleSpread));
        matTransform(&vel, &spread, &vel);
        if (d->mode & 1) {
            Matrix34 m;
            matIdent(&m);
            matRot(&m, 1, 0x4000);
            matTransform(&vel, &m, &vel);
        } else if (d->mode & 2) {
            Matrix34 m;
            matIdent(&m);
            matRot(&m, 2, d->yaw);
            matRot(&m, 1, d->pitch);
            matTransform(&vel, &m, &vel);
        } else {
            matTransform(&vel, &rot, &vel);
            if (flipX)
                vel.x = -vel.x;
            if (flipY)
                vel.y = -vel.y;
            if (swapXY) {
                float t = vel.x;
                vel.x = vel.y;
                vel.y = t;
            }
        }
        P_AddParticle(def, &off, &vel, 0.0f);
    }
}

// Queues the lines of lineBuffer as one GS packet: the GS state, then for each line whose two ends are in front of the camera and inside the view
// a colour and a vertex (12.4) per end, both moved towards the camera by the line's width.
void drawLines()
{
    if (nmLines) {
        Packet pk(glistp);
        pk.openTag();
        pk.put(0x11000000);
        pk.alignDirect();
        pk.openDirect();
        openGifPrim(pk, 0, 1, 0xC9);
        pk.setReg(GS_TEXFLUSH, 0);
        pk.setReg(GS_TEST, 0x71001);
        pk.setReg(GS_ALPHA, 0x48);
        for (int n = 0; n < nmLines; n++) {
            ParticleLine *l = &lineBuffer[n];
            Point3 a;
            a = l->from - Point3(worldCameraMatrix.m[2], worldCameraMatrix.m[5], worldCameraMatrix.m[8]) * l->width;
            float wa = matTransform(&a, &worldViewMatrix, &a) + l->width;
            if (wa < 20.0f)
                continue;
            if (fabsf(a.x) > wa * 1400.0f)
                continue;
            if (fabsf(a.y) > wa * 1000.0f)
                continue;
            a *= 1.0f / wa;
            Point3 b;
            b = l->to - Point3(worldCameraMatrix.m[2], worldCameraMatrix.m[5], worldCameraMatrix.m[8]) * l->width;
            float wb = matTransform(&b, &worldViewMatrix, &b) + l->width;
            if (wb < 20.0f)
                continue;
            if (fabsf(b.x) > wb * 1400.0f)
                continue;
            if (fabsf(b.y) > wb * 1000.0f)
                continue;
            b *= 1.0f / wb;
            int ax = (int)(a.x * 16.0f) + 0x8000;
            int ay = (int)(a.y * 16.0f) + 0x8000;
            int az = (int)(a.z * 16.0f);
            int bx = (int)(b.x * 16.0f) + 0x8000;
            int by = (int)(b.y * 16.0f) + 0x8000;
            int bz = (int)(b.z * 16.0f);
            pk.setColor(rgba(l->fromColor[0], l->fromColor[1], l->fromColor[2], l->fromColor[3]));
            putPoint(pk, ax, ay, az);
            pk.setColor(rgba(l->toColor[0], l->toColor[1], l->toColor[2], l->toColor[3]));
            putPoint(pk, bx, by, bz);
        }
        pk.closeGif();
        pk.closeDirect();
        pk.align();
        pk.closeDma();
        unsigned long long *list = glistp;
        glistp = (unsigned long long *)pk.end();
        drawAddToList(list, 3, 0, 0, 0);
        nmLines = 0;
    }
}

// XYZ3: a vertex without a drawing kick.
static inline void putPoint3(Packet &pk, int x, int y, int z) { pk.setReg(0xD, x | ((long)y << 16) | ((long)z << 32)); }

// A screen coordinate in 12.4, with the offset that puts 0 in the middle of the drawing area.
static inline int toScreen(float v) { return (int)(v * 16.0f) + 0x8000; }
#include "texture.h"
extern int GLISTSIZE;
extern unsigned long long *gstart;

// Draws the single sprites of singleBuffer: `mode` picks the sprites whose flag bit 2 matches; the
// packet takes the sprites of one texture and one flag set (bit 0: rotated, drawn as a quad of four vertices; bit 1: the
// other blend mode) at a time, taking each from the buffer (tex = 0) as it goes, and is added to draw list 3 (4 when mode).
// Each sprite is cut when it is behind the camera (w < 20) or outside the view (|x| > 700 w, |y| > 300 w).
void drawSingleParticles(int mode)
{
    if (nmSingle == 0)
        return;
    if (GLISTSIZE - (glistp - gstart) < 6000) {
        nmSingle = 0;
        return;
    }
    while (1) {
        _texture *tex = 0;
        int key = 0;
        int i;
        for (i = 0; i < nmSingle; i++) {
            if (singleBuffer[i].tex && mode == ((singleBuffer[i].spriteFlags & 4) != 0)) {
                tex = singleBuffer[i].tex;
                key = (short)singleBuffer[i].spriteFlags;
                break;
            }
        }
        if (i == nmSingle)
            return;
        Packet pk(glistp);
        pk.openTag();
        pk.put(0x11000000);
        pk.alignDirect();
        pk.openDirect();
        if (singleBuffer[i].spriteFlags & 1)
            openGifPrim(pk, 0, 1, 0x15C);
        else
            openGifPrim(pk, 0, 1, 0x15E);
        pk.setReg(GS_TEXFLUSH, 0);
        pk.setReg(GS_TEX0, 0);
        pk.setReg(GS_TEX1, 0x61);
        pk.setReg(GS_TEST, 0x71001);
        pk.setReg(GS_DIMX, 0x1212303012123030L);
        if (singleBuffer[i].spriteFlags & 2)
            pk.setReg(GS_ALPHA, 72);
        else
            pk.setReg(GS_ALPHA, 68);
        for (; i < nmSingle; i++) {
            SingleParticle *s = &singleBuffer[i];
            if (s->tex != tex)
                continue;
            if ((short)s->spriteFlags != key)
                continue;
            s->tex = 0;
            if (GLISTSIZE - ((unsigned long long *)pk.cur - gstart) < 6000)
                continue;
            Point3 a;
            a = s->pos - Point3(worldCameraMatrix.m[2], worldCameraMatrix.m[5], worldCameraMatrix.m[8]) * s->lift;
            float wa = matTransform(&a, &worldViewMatrix, &a) + s->lift;
            if (wa < 20.0f)
                continue;
            if (fabsf(a.x) > wa * 700.0f)
                continue;
            if (fabsf(a.y) > wa * 300.0f)
                continue;
            float iz = 1.0f / (wa - s->lift);
            float ia = 1.0f / wa;
            a.x *= ia;
            a.y *= ia;
            a.z *= iz;
            pk.setColor(rgba(s->r, s->g, s->b, s->a));
            int x = toScreen(a.x);
            int y = toScreen(a.y);
            int z = (int)(a.z * 16.0f);
            int h = (int)(s->size * 16.0f * ia);
            if (s->spriteFlags & 1) {
                int c = (int)(icos(s->angle) * h);
                int sn = (int)(isin(s->angle) * h);
                pk.setUV(0x10, 0x10);
                putPoint3(pk, x - c * 2, y - sn, z);
                pk.setUV((tex->width - 1) << 4, 0x10);
                putPoint3(pk, x + sn * 2, y - c, z);
                pk.setUV(0x10, (tex->height - 1) << 4);
                putPoint(pk, x - sn * 2, y + c, z);
                pk.setUV((tex->width - 1) << 4, (tex->height - 1) << 4);
                putPoint(pk, x + c * 2, y + sn, z);
            } else {
                pk.setUV(0x10, 0x10);
                putPoint(pk, x - h * 2, y - h, z);
                pk.setUV((tex->width - 1) << 4, (tex->height - 1) << 4);
                putPoint(pk, x + h * 2, y + h, z);
            }
        }
        pk.setReg(GS_DIMX, 0x3131757531317575L);
        pk.closeGif();
        pk.closeDirect();
        pk.align();
        pk.closeDma();
        unsigned long long *list = glistp;
        glistp = (unsigned long long *)pk.end();
        drawAddToList(list, mode ? 4 : 3, tex, 0, 0);
    }
}

extern ResourceMap particletex;
extern char objectDrawEnable;
extern int pushLevel;
extern float worldScrz;
void drawDistortionParticles(void);
void drawTrails();

// What a descriptor (0x40 bytes of a ParticleDef) holds of a distortion particle.
struct ParticleShape {
    int u0, v0;                 // 0x00
    float f08;                  // 0x08
    float sizeStep;             // 0x0C: per frame
    int u1, v1;                 // 0x10
    ParticleDef *self;          // 0x18
    float size;                 // 0x1C
    float colorStart[4];        // 0x20: [0] = how fast it wobbles
    float colorStep[4];         // 0x30
};
extern ResourceMap blanktex;
extern int engineDrawBufferStartAddress;

// BITBLTBUF: from where to where a copy inside the GS memory goes.
static inline void setCopy(Packet &pk, int sbp, int sbw, int spsm, int dbp, int dbw, int dpsm)
{
    pk.setReg(0x50, (long)(sbp | (sbw << 16) | (spsm << 24)) | ((long)dbp << 32) | ((long)dbw << 48) | ((long)dpsm << 56));
}
static inline unsigned packColor(int r, int g, int b, int a) { return (long)r | ((long)g << 8) | ((long)b << 16) | ((long)a << 24); }

// Draws the particles that bend the picture behind them (the fourth kind, of the global system only; at most 100): each copies the piece of the frame it
// covers, moved by a little that goes round with time, to the start of the texture memory and draws it as a fan of four triangles that fades to its edges.
void drawDistortionParticles(void)
{
    _texture *tex = (_texture *)blanktex.get();
    int i;
    for (i = 0; i < 4; i++) {
        ParticleList *l = &globalSystem.lists[3][i];
        if (l->first)
            break;
    }
    if (i == 4)
        return;
    if (GLISTSIZE - (glistp - gstart) < 3000)
        return;
    Packet pk(glistp);
    pk.openTag();
    pk.put(0x11000000);
    pk.alignDirect();
    pk.openDirect();
    openGifPrim(pk, 0, 1, 0x11D);
    pk.setReg(GS_TEXFLUSH, 0);
    pk.setReg(GS_TEX0, 0);
    setCopy(pk, engineDrawBufferStartAddress >> 13, 20, 2, 0, 2, 2);
    pk.setReg(GS_TEX1, 0x61);
    pk.setReg(GS_TEST, 0x71001);
    pk.setReg(GS_DIMX, 0x1212303012123030L);
    pk.setReg(GS_ALPHA, 68);
    pk.closeGif();
    int left = 100;
    for (i = 0; i < 4; i++) {
        ParticleList *l = &globalSystem.lists[3][i];
        ParticleBlock *first = l->first;
        if (!first)
            continue;
        ParticleBlock *last = l->last;
        int from = l->firstNm;
        int to = l->nextNm;
        ParticleBlock *b = first;
        while (1) {
            int start = 1;
            if (b == first)
                start = from;
            int end = 256;
            if (b == last)
                end = to;
            Particle *block = blocks[b - blockList];
            for (int n = start; n < end;) {
                if (left-- < 0)
                    break;
                Particle *p = &block[n];
                n++;
                if ((n & 31) == 31)
                    n += 2;
                float age = (short)P_FrameNum - p->time;
                ParticleShape *d = (ParticleShape *)&descList[(short)p->ref >> 2];
                float t = age * (1.0f / 4096.0f);
                Point3 pos(p->x + p->vx * t, p->y + p->vy * t, p->z + p->vz * t);
                float depth = matTransform(&pos, &worldViewMatrix, &pos);
                if (depth < 20.0f)
                    continue;
                if (fabsf(pos.x) > depth * 700.0f)
                    continue;
                if (fabsf(pos.y) > depth * 300.0f)
                    continue;
                float k = 1.0f / depth;
                int alpha = (int)(d->colorStart[3] + d->colorStep[3] * age);
                pos *= k;
                if (alpha <= 0)
                    continue;
                openGifPrim(pk, 0, 1, 0x15D);
                int a = alpha < 129 ? alpha : 128;
                int x = (int)(pos.x * 16.0f) + 0x8000;
                float size = d->size + d->sizeStep * age;
                int y = (int)(pos.y * 16.0f) + 0x8000;
                int h = (int)(size * 16.0f * k);
                int step = (int)(((short)P_FrameNum + n * 102) * d->colorStart[0]) & 63;
                int z = (int)(pos.z * 16.0f);
                h = h < 0 ? 0 : h;
                h = h > 496 ? 496 : h;
                int x0 = x - h * 2;
                int x1 = x + h * 2;
                int y0 = y - h;
                int y1 = y + h;
                int tw = ((h + 15) >> 4) * 4;
                int th = ((h + 15) >> 4) * 2;
                int sx = ((x0 - 0x8000) >> 4) + 640;
                int sy = ((y0 - 0x8000) >> 4) + 224;
                sx += *wigglyTab[step];
                sy += *(wigglyTab[step] + 1);
                if (sx < 0)
                    sx = 0;
                if (sx > 1278 - tw)
                    sx = 1278 - tw;
                if (sy < 0)
                    sy = 0;
                if (sy > 446 - th)
                    sy = 446 - th;
                // Copy the piece to the start of the texture memory (TRXPOS, TRXREG, TRXDIR: inside the GS memory).
                pk.setReg(0x51, sx | ((long)sy << 16));
                pk.setReg(0x52, tw | ((long)th << 32));
                pk.setReg(0x53, 2);
                pk.setReg(GS_TEXFLUSH, 0);
                int u0 = 16, v0 = 16;
                int u1 = (tw - 1) << 4;
                int v1 = (th - 1) << 4;
                pk.setUV((u0 + u1) >> 1, (v0 + v1) >> 1);
                pk.setColor(packColor(0x80, 0x80, 0x80, a));
                putPoint3(pk, (x0 + x1) >> 1, (y0 + y1) >> 1, z);
                pk.setColor(0x808080);
                pk.setUV(u0, v0);
                putPoint3(pk, x0, y0, z);
                pk.setUV(u1, v0);
                putPoint(pk, x1, y0, z);
                pk.setUV(u1, v1);
                putPoint(pk, x1, y1, z);
                pk.setUV(u0, v1);
                putPoint(pk, x0, y1, z);
                pk.setUV(u0, v0);
                putPoint(pk, x0, y0, z);
                pk.closeGif();
            }
            if (b == last)
                break;
            b = b->next;
        }
    }
    openGifPrim(pk, 0, 1, 0x11D);
    pk.setReg(GS_DIMX, 0x3131757531317575L);
    pk.closeGif();
    pk.closeDirect();
    pk.align();
    pk.closeDma();
    unsigned long long *list = glistp;
    glistp = (unsigned long long *)pk.end();
    drawAddToList(list, 2, tex, 0, 68);
}

// The sprite cell of a descriptor (its first part).
struct SpriteCell {
    int u0, v0;
    float f08, f0C;
    int u1, v1;
};

// Draws all particles of the frame: the trails, the single sprites, then one packet with the VU program's constants (the view, the GIF tags, the
// descriptor list) and the particles of the global system and of every open system (each with its own matrix), then the lines and the distortion. The
// cells of the animated rows of the texture move on first (row 4 every frame, rows 1 and 2 every other). Gives up when the display list is nearly full.
void P_DrawParticles(Matrix34 *camera)
{
    if (!objectDrawEnable)
        return;
    if (!pushLevel)
        drawTrails();
    if (!gameIsPaused()) {
        int even = !(frameNm & 1);
        for (int i = 0; i < 32; i++) {
            if (descListMark[i] == -1)
                continue;
            SpriteCell *d = (SpriteCell *)&descList[i];
            int row = d->v0 >> 9;
            if ((even && (row == 1 || row == 2)) || row == 4) {
                d->u0 += 512;
                d->u1 += 512;
                if (d->u0 >= 8192) {
                    d->u0 -= 8192;
                    d->u1 -= 8192;
                }
            }
        }
    }
    if (!pushLevel)
        drawSingleParticles(1);
    Packet pk(glistp);
    Matrix44 view;
    matMakeViewMatrix(&view, 0.99999999f, 0.46666664f, worldScrz, 1.0f, 4095.9375f, 18.0f, 1800.0f);
    view.m[0] *= 0.00125f;
    view.m[5] *= 0.0025f;
    view.m[10] = view.m[10] * 0.00048828872f - 1.0f;
    view.m[14] *= 0.00048828872f;
    pk.openTag();
    pk.put(0x11000000);
    pk.alignDirect();
    pk.direct(6);
    pk.openGif(0, 1);
    pk.setReg(GS_TEXFLUSH, 0);
    pk.setReg(GS_TEX0, 0);
    pk.setReg(GS_TEX1, 1);
    pk.setReg(GS_TEST, 0x71001);
    pk.setReg(GS_DIMX, 0x1212303012123030L);
    pk.closeGif();
    pk.put(0x13000000);
    pk.put(0x6C8AC000);
    Matrix44 world;
    matMul(&world, camera, &view);
    pk.putMatrix(world.m);
    pk.put(32);
    pk.put(0);
    pk.put(0);
    pk.putFloat((short)P_FrameNum);
    pk.putFloat(800.0f);
    pk.putFloat(400.0f);
    pk.putFloat(2.3058079e+18f);
    pk.putFloat(1.0f);
    pk.putFloat(526336.0f);
    pk.putFloat(526336.0f);
    pk.putFloat(3.919929597226071e+19f);
    pk.put(0);
    pk.put(0x801E);
    pk.put(0x50AB4000);
    pk.put(0x43431);
    pk.put(0);
    pk.put(0x801E);
    pk.put(0x4024C000);
    pk.put(0x4141);
    pk.put(0);
    pk.put(0);
    pk.put(0);
    pk.closeCnt();
#ifdef FAYDARK_PC
    // The VU expects 64 bytes for each, but `self`, which it does not read, makes them larger here.
    static char packed[2][32][0x40] __attribute__((aligned(16)));
    char (*entries)[0x40] = packed[drawFrameNm & 1];
    for (int i = 0; i < 32; i++) {
        memcpy(entries[i], descList[i].b, 0x18);
        memset(entries[i] + 0x18, 0, 4);
        memcpy(entries[i] + 0x1C, descList[i].b1C, 0x24);
    }
    pk.ref(entries, 128);
#else
    pk.ref(descList, 128);
#endif
    pk.openTag();
    pk.put(0x14000014);
    pk.put(0x10000000);
    pk.align();
    pk.closeCnt();
    drawPS(pk, &globalSystem);
    for (int i = 0; i < 16; i++) {
        if (!PS[i].id)
            continue;
        Matrix44 clip;
        Matrix34 place;
        matMul(&place, &PS[i].matrix, camera);
        matMul(&clip, &place, &view);
        pk.openTag();
        pk.put(0x6C04C000);
        pk.putMatrix(clip.m);
        pk.put(0x1400004A);
        pk.put(0x10000000);
        pk.align();
        pk.closeCnt();
        drawPS(pk, &PS[i]);
    }
    Matrix44 last;
    matMul(&last, camera, &view);
    pk.openTag();
    pk.put(0x6C04C000);
    pk.putMatrix(last.m);
    pk.put(0x1400004A);
    pk.put(0x10000000);
    pk.align();
    pk.closeCnt();
    if (GLISTSIZE - (glistp - gstart) < 3000)
        return;
    pk.openTag();
    pk.alignDirect();
    pk.direct(3);
    pk.openGif(0, 1);
    pk.setReg(GS_DIMX, 0x3131757531317575L);
    pk.setReg(GS_TEX1, 0x61);
    pk.closeGif();
    pk.align();
    pk.closeDma();
    unsigned long long *list = glistp;
    glistp = (unsigned long long *)pk.end();
    drawAddToList(list, 4, (_texture *)particletex.get(), 0, 0);
    if (GLISTSIZE - (glistp - gstart) < 3000) {
        nmSingle = 0;
        return;
    }
    if (!pushLevel)
        drawSingleParticles(0);
    nmSingle = 0;
    if (GLISTSIZE - (glistp - gstart) < 3000)
        return;
    drawLines();
    if (GLISTSIZE - (glistp - gstart) < 6000)
        return;
    drawDistortionParticles();
}
