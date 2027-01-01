// evaluateAnimation (unit main/AnimationState): works out the pose of an animation state.
#include "animmotion.h"
#include "light.h"          // Packet

// The pose of a state, as it goes to the VU: a tag, then three rows of four shorts per bone.
struct PoseResult {
    int pad00;                  // 0x000
    unsigned unpack;            // 0x004: the VIF code
    short bones;                // 0x008
    short pad0A[3];
    short rows[64][3][4];       // 0x010
    AnimationState *owner;      // 0x610
    PoseResult *prev;           // 0x614: list of poses, most recently used first
    PoseResult *next;           // 0x618
    int lastUsed;               // 0x61C: drawFrameNm
};

// How a bone stands within its parent.
struct BonePlace {
    Quat rot;                   // 0x00
    Point3 pos;                 // 0x10
    int pad1C;
    BonePlace() {}
};

extern PoseResult *arList;
extern PoseResult *arListBack;
extern PoseResult emergencyResult;
extern int drawFrameNm;
extern unsigned long long *glistp;
void quatNormalize(Quat *q);
int extractRotation(Quat *q);

// The minimum and maximum as the EE computes them.
static inline float minF(float a, float b)
{
    float r;
#ifdef FAYDARK_PC
    r = a < b ? a : b;
#else
    asm("min.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
#endif
    return r;
}
static inline float maxF(float a, float b)
{
    float r;
#ifdef FAYDARK_PC
    r = a > b ? a : b;
#else
    asm("max.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
#endif
    return r;
}

static inline Quat operator-(const Quat &a) { return Quat(-a.w, -a.x, -a.y, -a.z); }

// Takes the pose out of the list and puts it back in front.
static inline void moveToFront(PoseResult *r)
{
    if (r->next) {
        if (r->prev)
            r->prev->next = r->next;
        else
            arListBack = r->next;
        r->next->prev = r->prev;
        r->prev = arList;
        arList->next = r;
        arList = r;
        r->next = 0;
    }
}

// The VIF code that unpacks `num` vectors (vn, vl: their format) to `addr`; with `flg` the address counts from TOPS.
static inline unsigned unpackCode(int addr, int num, int vn, int vl, int flg)
{
    unsigned code = 0x60000000 | addr;
    code |= (num << 16) | (vl << 24);
    code |= (vn << 26) | (flg << 15);
    return code;
}

#ifdef FAYDARK_PC
// What the program loadVU0Program does (entries 0x10 and 0x20). The matrices of a bone and of all above it lie on a stack, three rows each: a bone finds
// its parent's at `parent` and puts its own behind that. The order of the additions is the original's, and with it the last bit.
static float boneStack[256][4];
static int boneRows[3][4];

static void startBones()
{
    for (int k = 0; k < 3; k++)
        for (int i = 0; i < 4; i++)
            boneStack[k][i] = i == k ? 1.0f : 0.0f;
}

static void startBone(BonePlace *place, long *offset, int parent)
{
    const float *q = (const float *)place, *pos = q + 4;
    float a[4], b[4], c[4];                         // the rotation times twice its x, y and z
    for (int i = 0; i < 4; i++) {
        a[i] = q[i] * (q[0] + q[0]);
        b[i] = q[i] * (q[1] + q[1]);
        c[i] = q[i] * (q[2] + q[2]);
    }
    float m[3][4] = {{1.0f - b[1], 0.0f + b[0], 0.0f + c[0], pos[0]}, {b[0] + c[3], 1.0f - a[0], 0.0f + c[1], pos[1]}, {c[0] - b[3], c[1] + a[3], 1.0f - a[0], pos[2]}};
    m[0][0] -= c[2];
    m[0][1] -= c[3];
    m[0][2] += b[3];
    m[1][1] -= c[2];
    m[1][2] -= a[3];
    m[2][2] -= b[1];
    short at[4];
    memcpy(at, offset, sizeof at);                  // the bone's offset in 64ths
    for (int k = 0; k < 3; k++) {
        const float *up = boneStack[(parent + k) & 255];
        float row[4];
        for (int i = 0; i < 4; i++) {
            row[i] = m[0][i] * up[0];
            row[i] += m[1][i] * up[1];
            row[i] += m[2][i] * up[2];
            row[i] += (i == 3 ? 1.0f : 0.0f) * up[3];
        }
        float w = at[0] / 64.0f * row[0];
        w += at[1] / 64.0f * row[1];
        w += at[2] / 64.0f * row[2];
        w += row[3];
        for (int i = 0; i < 3; i++)
            boneRows[k][i] = (int)(row[i] * 4096.0f);
        boneRows[k][3] = (int)(w * 4.0f * 16.0f);
        memcpy(boneStack[(parent + 3 + k) & 255], row, sizeof row);
    }
}

static void readBone(short (*rows)[4])
{
    for (int k = 0; k < 3; k++)
        for (int i = 0; i < 4; i++)
            rows[k][i] = (short)boneRows[k][i];
}
#else
// Starts the VU program that puts a bone into the space of its parent: %0 is the bone's four shorts of offset, taken as one long.
static inline void startBone(BonePlace *place, long *offset, int parent)
{
    asm volatile("ld %0,0(%0)\n\tlqc2 $vf5,0(%1)\n\tpextlh %0,%0,$0\n\tlqc2 $vf12,16(%1)\n\tpsraw %0,%0,10\n\tqmtc2 %0,$vf10\n\tctc2 %2,$vi1\n\tvcallms 0x20" : "+r" (offset) : "r" (place), "r" (parent));
}

// Reads the three rows of the bone's matrix from the VU, each packed to four shorts.
static inline void readBone(short (*rows)[4])
{
    long row = 0;
    asm volatile("qmfc2.i %0,$vf25\n\tppach %0,$0,%0\n\tsd %0,0(%1)\n\tqmfc2.i %0,$vf26\n\tppach %0,$0,%0\n\tsd %0,8(%1)\n\tqmfc2.i %0,$vf27\n\tppach %0,$0,%0\n\tsd %0,16(%1)" : "+r" (row) : "r" (rows));
}
#endif

// Works out the pose of `a`: the topmost slot that covers all bones gives the start, the slots above it are blended in by their weights, and the
// VU turns the places of the bones into the matrices of the model. With `all` nothing happens (current = 0) when every pose was used in the last
// three frames; else the emergency pose is taken.
void evaluateAnimation(AnimationState *a, bool all)
{
    PoseResult *r = arListBack;
    while (r != arList && r->lastUsed >= drawFrameNm - 3)
        r = r->next;
    if (r == arList) {
        if (all) {
            a->current = 0;
            return;
        }
        a->current = (int *)&emergencyResult;
    } else
        a->current = (int *)r;
    unsigned long missing = -1;
    int i;
    for (i = a->count - 1; i >= 0; i--) {
        if (minF(a->slots[i].weightIn, a->slots[i].weightOut) >= 1.0f && a->slots[i].position >= 0.0f) {
            missing &= ((AnimationHeader *)a->slots[i].anim)->mask;
            if (!missing)
                break;
        }
    }
    if (i < 0) {
        a->current = 0;
        return;
    }
    if (((PoseResult *)a->current)->owner)
        ((PoseResult *)a->current)->owner->current = 0;
    ((PoseResult *)a->current)->owner = a;
    moveToFront((PoseResult *)a->current);
    animComponent *slot = &a->slots[i];
    char store[65 * 32];
    BonePlace *places = (BonePlace *)store;
    int bones = ((AnimationHeader *)slot->anim)->numBones;
    updateAnimation(slot);
    AnimFrame *frame = slot->frame;
    float time = slot->position;
    int b;
    for (b = 0; b < bones; b++) {
        places[b].rot = frame->bones[b].rot + frame->bones[b].spin * (time - frame->bones[b].rotTime);
        if (b == 0 && (slot->flags & 0x4000))
            extractRotation(&places[b].rot);
        float d = time - frame->bones[b].time;
        if (b != 0 || !(slot->flags & 0x800)) {
            places[b].pos.x = frame->bones[b].pos.x + frame->bones[b].vel.x * d;
            places[b].pos.y = frame->bones[b].pos.y + frame->bones[b].vel.y * d;
        } else {
            places[b].pos.x = 0.0f;
            places[b].pos.y = 0.0f;
        }
        places[b].pos.z = frame->bones[b].pos.z + frame->bones[b].vel.z * d;
    }
    for (i++; i < a->count; i++) {
        slot = &a->slots[i];
        float time = slot->position;
        if (time < 0.0f)
            continue;
        float weight = minF(slot->weightIn, slot->weightOut);
        weight = minF(maxF(weight, 0.0f), 1.0f);
        if (slot->flags & 0x100)
            weight = evalHermite(weight, 0.0f, 1.0f, 0.0f, 0.0f);
        if (weight < 0.001f)
            continue;
        updateAnimation(slot);
        AnimFrame *frame = slot->frame;
        for (b = 0; b < bones; b++) {
            if ((int)(((long)((AnimationHeader *)slot->anim)->mask >> b) & 1))
                continue;
            Quat rot;
            rot = frame->bones[b].rot + frame->bones[b].spin * (time - frame->bones[b].rotTime);
            if (b == 0 && (slot->flags & 0x4000))
                extractRotation(&rot);
            Quat was = places[b].rot;
            float apart = (was.w - rot.w) * (was.w - rot.w) + (was.x - rot.x) * (was.x - rot.x) +
                        (was.y - rot.y) * (was.y - rot.y) + (was.z - rot.z) * (was.z - rot.z);
            float together = (was.w + rot.w) * (was.w + rot.w) + (was.x + rot.x) * (was.x + rot.x) +
                           (was.y + rot.y) * (was.y + rot.y) + (was.z + rot.z) * (was.z + rot.z);
            if (together < apart) {
                rot.x = -rot.x;
                rot.y = -rot.y;
                rot.z = -rot.z;
                rot.w = -rot.w;
            }
            while (rot.w - was.w > 3.1415926f)
                rot.w -= 6.2831852f;
            while (was.w - rot.w < -3.1415926f)
                rot.w += 6.2831852f;
            float keep = 1.0f - weight;
            places[b].rot.w = was.w * keep + rot.w * weight;
            places[b].rot.x = was.x * keep + rot.x * weight;
            places[b].rot.y = was.y * keep + rot.y * weight;
            places[b].rot.z = was.z * keep + rot.z * weight;
            float d = time - frame->bones[b].time;
            if (b != 0 || !(slot->flags & 0x800)) {
                places[b].pos.x = places[b].pos.x * keep + (frame->bones[b].pos.x + frame->bones[b].vel.x * d) * weight;
                places[b].pos.y = places[b].pos.y * keep + (frame->bones[b].pos.y + frame->bones[b].vel.y * d) * weight;
            } else {
                places[b].pos.x *= keep;
                places[b].pos.y *= keep;
            }
            places[b].pos.z = places[b].pos.z * (1.0f - weight) + (frame->bones[b].pos.z + frame->bones[b].vel.z * d) * weight;
        }
    }
    PoseResult *pose = (PoseResult *)a->current;
    signed char *parents = (signed char *)(char *)((AnimationHeader *)slot->anim)->f10;
    long *offsets = (long *)(char *)((AnimationHeader *)slot->anim)->f0C;
    Packet pk;
    pk.cur = (unsigned *)glistp;
    pose->unpack = unpackCode(0, bones * 3 + 1, 3, 1, 1);
    pose->bones = bones;
#ifdef FAYDARK_PC
    startBones();
#else
    asm volatile("vcallms 0x10");
#endif
    int n = 0;
    quatNormalize(&places[0].rot);
    short (*rows)[3][4] = pose->rows;
    for (; n < bones; n++) {
        startBone(&places[n], &offsets[n], parents[n] * 3);
        BonePlace *p = &places[n];
        float s = 1.0f / sqrtf(p[1].rot.w * p[1].rot.w + p[1].rot.x * p[1].rot.x + p[1].rot.y * p[1].rot.y + p[1].rot.z * p[1].rot.z);
        p[1].rot.w *= s;
        p[1].rot.x *= s;
        p[1].rot.y *= s;
        p[1].rot.z *= s;
        readBone(rows[n]);
    }
    if (n < 64) {
        rows[n][0][0] = 0;
        rows[n][0][1] = 0;
        rows[n][0][2] = 0;
        rows[n][0][3] = 0;
        rows[n][1][0] = 0;
        rows[n][1][1] = 0;
        rows[n][1][2] = 0;
        rows[n][1][3] = 0;
        rows[n][2][0] = 0;
        rows[n][2][1] = 0;
        rows[n][2][2] = 0;
        rows[n][2][3] = 0;
    }
}
