// Unit main/AnimationState.

#define ANIMFRAME_BONES
#include "../ptrint.h"
#include "animationstate.h"
#include "math3d.h"
#define PACKET_BUILDER         // Packet's member functions (light.h)
#include "light.h"          // Packet
#include "body.h"           // Quat
#include "creature.h"       // iatan2

extern unsigned int eRandState;
extern float groupVolumeScale[];    // volume of each sound group
extern float pitchTab[128];         // 1.0 in the middle (64)
struct _vagHeader;

// Also animRemove below: draft from the asm, 41/107 aligned.
// Drops the slots that are not marked permanent (0x1000), keeping the others in order.
void animRemoveNonpermanentAnimations(AnimationState *a)
{
    int kept = 0;
    for (int i = 0; i < a->count; i++) {
        if (!(a->slots[i].flags & 0x1000)) {
            if (a->slots[i].frame) {
                a->slots[i].frame->owner = 0;
                a->slots[i].frame = 0;
            }
        } else {
            a->slots[kept] = a->slots[i];
            if (a->slots[i].frame && kept != i) {
                a->slots[kept].frame->owner = &a->slots[kept];
                a->slots[i].frame = 0;
            }
            kept++;
        }
    }
    a->count = kept;
}

void animResetFramestates(AnimationState *a)
{
    if (a->current != 0) {
        *(AnimationState **)((char *)a->current + 0x610) = 0;
        a->current = 0;
    }
    for (int i = 0; i < a->count; i++) {
        if (a->slots[i].frame != 0) {
            a->slots[i].frame->owner = 0;
            a->slots[i].frame = 0;
        }
    }
}

int animAdvanceAnimation(AnimationState *a, Point3 *pos, Point2 *vel, short *turn)
{
    return animAdvanceAnimationTime(a, 1.0f, pos, vel, turn);
}

// Puts h in the next free slot, playing at full weight. The slot address is taken before the capacity test.
void animAdd(AnimationState *a, AnimationHeader *h, int mode)
{
    if (!h)
        return;
    animComponent *s = &a->slots[a->count];
    if (a->count < a->capacity) {
        a->count = a->count + 1;
        s->anim = (AnimData *)h;
        a->status |= mode;
        AnimFrame *f = s->frame;
        s->position = 0;
        s->nextEvent = 0;
        if (f) {
            f->owner = 0;
            s->frame = 0;
        }
        s->flags = mode;
        float one = 1.0f;
        float zero = 0.0f;
        s->weightOut = one;
        s->weightIn = one;
        s->weightOutStep = zero;
        s->weightInStep = zero;
    }
}

// Turns the offsets in a freshly loaded animation into pointers: the header's tables, then every entry of the sound list
// (it ends with a zero).
void animInitAnimation(AnimationHeader * h) {
    ptrint base = (ptrint) h;
#ifdef FAYDARK_PC
    FILE_RELOCATE(h->motion, h);
    FILE_RELOCATE(h->f10, h);
    FILE_RELOCATE(h->f0C, h);
    if (h->sounds) {
        FILE_RELOCATE(h->sounds, h);
        AnimSoundEntry *e = h->sounds;
        for (int i = 0; e[i].name; i++)
            FILE_RELOCATE(e[i].name, h);
    }
    if (h->events)
        FILE_RELOCATE(h->events, h);
#else
    h->motion = h->motion + base;
    h->f10 = h->f10 + base;
    h->f0C = h->f0C + base;
    if (h->sounds) {
        AnimSoundEntry * e = (AnimSoundEntry *) ((char *) h->sounds + base);
        h->sounds = e;
        for (int i = 0; e[i].name; i++)
            e[i].name += base;
    }
    if (h->events) h->events = h->events + base;
#endif
}

// animAdd with the two weights and their steps given (the first float parameter is not used).
void animAddHairy(AnimationState *a, AnimationHeader *h, float unused, float weightIn, float weightInStep, float weightOut, float weightOutStep, int mode)
{
    if (!h)
        return;
    animComponent *s = &a->slots[a->count];
    if (a->count < a->capacity) {
        a->count = a->count + 1;
        s->anim = (AnimData *)h;
        a->status |= mode;
        AnimFrame *f = s->frame;
        s->position = 0;
        s->nextEvent = 0;
        if (f) {
            f->owner = 0;
            s->frame = 0;
        }
        s->weightIn = weightIn;
        s->weightInStep = weightInStep;
        s->weightOut = weightOut;
        s->weightOutStep = weightOutStep;
        s->flags = mode;
    }
}

// The slot playing h, or 0.
animComponent *animGetAnimComponent(AnimationState *a, AnimationHeader *h)
{
    if (!a || !h)
        return 0;
    for (int i = 0; i < a->count; i++) {
        if (a->slots[i].anim == (AnimData *)h)
            return &a->slots[i];
    }
    return 0;
}

// animGetAnimComponent as the inline the other callers in this unit expand.
static inline animComponent *findComponent(AnimationState *a, AnimationHeader *h)
{
    if (!a || !h)
        return 0;
    for (int i = 0; i < a->count; i++) {
        if (a->slots[i].anim == (AnimData *)h)
            return &a->slots[i];
    }
    return 0;
}

// Sets the blend of the slot playing h (its fade and the other floats start over).
void animSetBlend(AnimationState *a, AnimationHeader *h, float blend)
{
    animComponent *s = findComponent(a, h);
    if (s) {
        s->weightIn = blend;
        s->weightOut = 1.0f;
        s->weightInStep = 0.0f;
        s->weightOutStep = 0.0f;
    }
}

// Its float constants are literals, as in the original (declared as extern D_ floats they compiled differently).
// Adds h in a slot of its own, fading in over `fadeIn` seconds and fading out `fadeOut` seconds before its end; it
// takes the last slot when they are all in use.
void animAddOneShot(AnimationState *a, AnimationHeader *h, float fadeIn, float fadeOut, int mode)
{
    if (h) {
        int n = a->count;
        if (n >= a->capacity) {
            n--;
            if (a->slots[n].frame) {
                a->slots[n].frame->owner = 0;
                a->slots[n].frame = 0;
            }
        }
        animComponent *s = &a->slots[n];
        a->count = n + 1;
        a->status |= mode;
        s->anim = (AnimData *)h;
        s->position = 0;
        s->nextEvent = 0;
        if (s->frame) {
            s->frame->owner = 0;
            s->frame = 0;
        }
        s->flags = mode;
        s->weightIn = 0;
        float in;
        if (fadeIn < 0.016666666f)
            in = 1.0f;
        else
            in = 1.0f / (fadeIn * 60.0f);
        s->weightInStep = in;
        float out;
        if (fadeOut < 0.016666666f)
            out = 1.0f;
        else
            out = 1.0f / (fadeOut * 60.0f);
        s->weightOutStep = -out;
        float seconds = (float)h->length * 0.016666666f * 60.0f;
        s->weightOut = seconds * out;
    }
}

// Adds h in a slot of its own, fading in over `time` seconds (not at all when it is the first); it takes the last slot
// when they are all in use.
void animAddTransitionTo(AnimationState *a, AnimationHeader *h, float time, int mode)
{
    if (h) {
        int n = a->count;
        if (n >= a->capacity) {
            n--;
            if (a->slots[n].frame) {
                a->slots[n].frame->owner = 0;
                a->slots[n].frame = 0;
            }
        }
        if (n == 0)
            time = 0.0f;
        animComponent *s = &a->slots[n];
        a->count = n + 1;
        a->status |= mode;
        s->anim = (AnimData *)h;
        s->position = 0;
        s->nextEvent = 0;
        if (s->frame) {
            s->frame->owner = 0;
            s->frame = 0;
        }
        s->flags = mode;
        float rate;
        s->weightIn = 0;
        if (time < 0.016666666f)
            rate = 1.0f;
        else
            rate = 1.0f / (time * 60.0f);
        s->weightInStep = rate;
        s->weightOut = 1.0f;
        s->weightOutStep = 0;
    }
}

// The smaller of two, by the EE's own instruction: retail runs it even where both values are known to be 1.0 (Camera::DisableZooming),
// which a minimum written in C++ would not survive.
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

// Lets the slot that plays h come in over `time` seconds (at once below a sixtieth), from the weight it has now.
void animInc(AnimationState *a, AnimationHeader *h, float time)
{
    animComponent *s = findComponent(a, h);
    if (s) {
        float v = minF(s->weightIn, s->weightOut);
        s->weightIn = v;
        if (v < 0.0f)
            s->weightIn = 0.0f;
        float rate;
        if (time < 0.016666666f)
            rate = 1.0f;
        else
            rate = 1.0f / (time * 60.0f);
        s->weightInStep = rate;
        s->weightOut = 1.0f;
    }
}

// The same, fading out.
void animDec(AnimationState *a, AnimationHeader *h, float time)
{
    animComponent *s = findComponent(a, h);
    if (s) {
        s->weightIn = minF(s->weightIn, s->weightOut);
        if (s->weightIn > 1.0f)
            s->weightIn = 1.0f;
        float rate;
        if (time < 0.016666666f)
            rate = 1.0f;
        else
            rate = 1.0f / (time * 60.0f);
        s->weightOut = 0;
        s->weightInStep = -rate;
    }
}

// Adds h behind the last slot, positioned so that it starts where that one ends.
void animAddToEnd(AnimationState *a, AnimationHeader *h, int mode)
{
    if (!h)
        return;
    animComponent *s = &a->slots[a->count];
    animComponent *prev = s - 1;
    float fa = (float)((AnimationHeader *)prev->anim)->length;
    float fb = prev->position;
    if (a->count < a->capacity) {
        a->count = a->count + 1;
        s->anim = (AnimData *)h;
        a->status |= mode;
        AnimFrame *f = s->frame;
        s->position = fb - fa;
        if (f) {
            f->owner = 0;
            s->frame = 0;
        }
        s->flags = mode;
        float one = 1.0f;
        s->weightOutStep = 0.0f;
        s->weightInStep = 0.0f;
        s->weightIn = one;
        s->weightOut = one;
    }
}

// After a slot has been moved: brings its frame state up to the new position.
static inline void syncFrame(animComponent *s)
{
    if (s->flags & 0x800) {
        updateAnimation(s);
        AnimFrame *f = s->frame;
        float d = s->position - (float)f->bones[0].time;
        f->bones[0].x = f->bones[0].x - (f->bones[0].x + f->bones[0].dx * d);
        f->bones[0].y = f->bones[0].y - (f->bones[0].y + f->bones[0].dy * d);
    }
}

// Jumps the newest slot to its end.
void animSetToEnd(AnimationState *a)
{
    if (a->current) {
        int *cur = a->current;
        a->current = 0;
        *(AnimationState **)&cur[0x610 / 4] = 0;
    }
    if (a->count) {
        int last = a->count - 1;
        animComponent *s = &a->slots[last];
        s->position = (float)((AnimationHeader *)s->anim)->length;
        syncFrame(s);
    }
}

extern "C" float fmodf(float, float);
extern int frameNm;

// Its float constants are literals, as in the original (declared as extern D_ floats they compiled differently).
// Puts every slot at the position the global frame counter gives it (60 frames a second of the scale in 0.016666666f).
void animGlobalSync(AnimationState *a)
{
    for (int i = 0; i < a->count; i++) {
        animComponent *s = &a->slots[i];
        s->position = fmodf((float)frameNm * 0.016666666f * 60.0f, (float)((AnimationHeader *)s->anim)->length);
        syncFrame(s);
    }
}

// The evaluated pose of an animation: a 16-byte header with the bone count at 8, then one 0x18-byte matrix per bone
// (three columns of three 1/4096 rotation entries and a 1/64 translation entry, 8 bytes each).
struct AnimPose {
    int pad00;
    int pad04;
    short bones;
    short pad0A;
    int pad0C;
    short m[1][3][4];           // 0x10: [bone][column]: three rotation entries, then the translation's
};

extern AnimPose identityResult;
void evaluateAnimation(AnimationState *a, bool all);

// An evaluated pose with the bookkeeping the evaluator keeps behind it (AnimPose is its start).
struct AnimResult {
    AnimPose pose;
    char pad[0x610 - sizeof(AnimPose)];
    AnimationState *owner;      // 0x610: the state using it
    AnimResult *prev;           // 0x614: list of results, most recently used first
    AnimResult *next;           // 0x618
    int lastUsed;               // 0x61C: drawFrameNm of the last use
};

extern AnimResult *arList;
extern AnimResult *arListBack;
extern int drawFrameNm;
extern AnimResult emergencyResult;

// Takes the pose out of the list and puts it back in front as the most recently used one (the front one stays where it is).
inline void useResult(AnimResult *r)
{
    r->lastUsed = drawFrameNm;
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

// `other` is not used: retail's frame has its 16 bytes and nothing touches them (as in modelDraw and modelDrawMatrix).
// Loads the pose of a state into the packet: a DMA ref tag to the pose, then an MSCAL.
void animLoadBoneMatricies(Packet *p, AnimationState *a)
{
    Packet other;
    AnimResult *r = (AnimResult *)a->current;
    if (r == &emergencyResult) {
        a->current = 0;
        r->owner = 0;
        r = 0;
    }
    if (r == 0) {
        evaluateAnimation(a, true);
        r = (AnimResult *)a->current;
    }
    AnimResult *pose = r;
    if (r)
        useResult(r);
    else
        pose = (AnimResult *)&identityResult;
    p->ref(pose, (long)(pose->pose.bones * 0x18 + 0x1F) >> 4);
    p->tag = p->cur;
    ((unsigned long *)p->cur)[0] = 0x10000000;
    ((unsigned long *)p->cur)[1] = 0x1400003A;
    p->cur += 4;
}

inline int minInt(int a, int b) { return a < b ? a : b; }

// The matrix of one bone (clamped to the pose's bones) of the animation's current pose.
void animGetBoneMatrix(AnimationState *a, int bone, Matrix34 *out)
{
    if (a->current == 0)
        evaluateAnimation(a, false);
    AnimPose *pose = (AnimPose *)a->current;
    if (pose == 0)
        pose = &identityResult;
    bone = maxInt(bone, 0);
    bone = minInt(bone, pose->bones - 1);
    for (int row = 0; row < 3; row++) {
        for (int col = 0; col < 3; col++)
            out->m[row * 3 + col] = (float)pose->m[bone][col][row] * (1.0f / 4096.0f);
    }
    out->m[9] = (float)pose->m[bone][0][3] * (1.0f / 64.0f);
    out->m[10] = (float)pose->m[bone][1][3] * (1.0f / 64.0f);
    out->m[11] = (float)pose->m[bone][2][3] * (1.0f / 64.0f);
}

extern AnimFrame *fsList;           // the most recently taken frame state
extern AnimFrame *fsListBack;       // the least recently taken one

// The same for a frame state.
inline void useFrame(AnimFrame *f)
{
    if (f->next) {
        if (f->prev)
            f->prev->next = f->next;
        else
            fsListBack = f->next;
        f->next->prev = f->prev;
        f->prev = fsList;
        fsList->next = f;
        fsList = f;
        f->next = 0;
    }
}

// Hands out the frame state at the back of the list. Frame states whose slots keep one for good (flags 0x4800) are
// moved to the front first.
AnimFrame *getFreeFrameState(void)
{
    while (fsListBack->owner && (fsListBack->owner->flags & 0x4800))
        useFrame(fsListBack);
    AnimFrame *p = fsListBack;
    fsListBack = p->next;
    p->next->prev = 0;
    if (p->owner)
        p->owner->frame = 0;
    p->prev = fsList;
    fsList->next = p;
    fsList = p;
    p->f08 = 1000000;
    p->next = 0;
    p->bones[0].x = 0;
    p->bones[0].y = 0;
    p->owner = 0;
    return p;
}

// The part of a frame state after its list links, copied as one block (0xF00 bytes from 0x1C).
struct FrameBlock {
    int w[0x3C0];
};

// A state copied from another one: every slot that keeps a frame state of its own (flags 0x4800) gets a fresh one with
// the contents of the original's; the others get none.
AnimationState::AnimationState(const AnimationState &other)
{
    *this = other;
    current = 0;
    for (int i = 0; i < capacity; i++) {
        if (!(slots[i].flags & 0x4800)) {
            slots[i].frame = 0;
        } else {
            AnimFrame *f = getFreeFrameState();
            slots[i].frame = f;
            f->owner = &slots[i];
            AnimFrame *src = other.slots[i].frame;
            f->f08 = src->f08;
            f->f00 = src->f00;
            f->f04 = src->f04;
            *(FrameBlock *)f->bones = *(FrameBlock *)src->bones;
        }
    }
}

AnimationState4::AnimationState4(const AnimationState4 &other)
{
    *this = other;
    current = 0;
    for (int i = 0; i < capacity; i++) {
        if (!other.slots[i].frame) {
            slots[i].frame = 0;
        } else if (!(slots[i].flags & 0x4800)) {
            slots[i].frame = 0;
        } else {
            AnimFrame *f = getFreeFrameState();
            slots[i].frame = f;
            f->owner = &slots[i];
            AnimFrame *src = other.slots[i].frame;
            f->f08 = src->f08;
            f->f00 = src->f00;
            f->f04 = src->f04;
            *(FrameBlock *)f->bones = *(FrameBlock *)src->bones;
        }
    }
}

AnimationState8::AnimationState8(const AnimationState8 &other)
{
    *this = other;
    current = 0;
    for (int i = 0; i < capacity; i++) {
        if (!other.slots[i].frame) {
            slots[i].frame = 0;
        } else if (!(slots[i].flags & 0x4800)) {
            slots[i].frame = 0;
        } else {
            AnimFrame *f = getFreeFrameState();
            slots[i].frame = f;
            f->owner = &slots[i];
            AnimFrame *src = other.slots[i].frame;
            f->f08 = src->f08;
            f->f00 = src->f00;
            f->f04 = src->f04;
            *(FrameBlock *)f->bones = *(FrameBlock *)src->bones;
        }
    }
}

// The frame states (0xF1C bytes each) and the evaluated poses (0x620 bytes each) the animation system hands out, both
// kept in lists with the most recently used first.
extern AnimFrame frameStates[150];
extern AnimResult animResults[100];
extern "C" void *memset(void *, int, __SIZE_TYPE__);
extern "C" float powf(float, float);
extern unsigned long long *glistp;

// Links all the frame states and poses into their lists, builds the identity pose (1.0 on the diagonal of every
// bone) and fills the pitch table.
void animInit(void)
{
    int i;
    memset(frameStates, 0, sizeof(frameStates));
    fsList = &frameStates[0];
    frameStates[0].prev = &frameStates[1];
    for (i = 1; i < 149; i++) {
        frameStates[i].prev = &frameStates[i + 1];
        frameStates[i].next = &frameStates[i - 1];
    }
    fsListBack = &frameStates[i];
    frameStates[i].next = &frameStates[i - 1];

    memset(animResults, 0, sizeof(animResults));
    arList = &animResults[0];
    animResults[0].prev = &animResults[1];
    for (i = 1; i < 99; i++) {
        animResults[i].prev = &animResults[i + 1];
        animResults[i].next = &animResults[i - 1];
    }
    arListBack = &animResults[i];
    animResults[i].next = &animResults[i - 1];

    identityResult.bones = 64;
    Packet pk(glistp);                          // nothing uses it, but retail has its store
    identityResult.pad04 = 0x6DC18000;          // the UNPACK code of the bones
    short (*m)[3][4] = identityResult.m;
    for (int b = 0; b < 64; b++) {
        for (int c = 0; c < 3; c++) {
            for (int k = 0; k < 3; k++) {
                if (c == k)
                    m[b][c][k] = 0x1000;
            }
        }
    }
    for (int n = -64; n < 64; n++)
        pitchTab[n + 64] = powf(1.0594631f, (float)n);
}

// Starts a VIF packet that loads the identity matrices: a DMA tag (cnt) followed by an MSCAL.
void animLoadIdentityMatricies(Packet *p)
{
    unsigned long long *q = (unsigned long long *)p->cur;
    p->tag = (unsigned *)q;
    q[0] = 0x10000000;
    q[1] = 0x1400001E;
    p->cur = (unsigned *)(q + 2);
}

AnimationState::~AnimationState()
{
    if (current) {
        *(AnimationState **)&current[0x610 / 4] = 0;
        current = 0;
    }
    for (int i = 0; i < capacity; i++) {
        if (slots[i].frame) {
            slots[i].frame->owner = 0;
            slots[i].frame = 0;
        }
    }
}

#include "animsound.h"
extern "C" int strcmp(const char *, const char *);
ptrint soundMapSound(char *name, int unused);
float soundComputeSequenceLength(AnimationHeader *h);

// A sound attached to an animation: pitch and volume entries (indices into pitchTab around 64), each with a random
// spread, and a random delay.

extern "C" float powf(float, float);
int soundPlaySound(_vagHeader *snd, Point3 *at, float rate, float volume, float delay);

// Plays the sound of an animation with the randomness its entry asks for.
void animPlaySound(void *vag, Point3 *at, animSound *snd, int group)
{
    if (vag) {
        int volume = snd->volume * 2;
        if (snd->volumeSpread > 0) {
            eRandState = eRandState * 0x19660D + 0x3C6EF35F;
            volume += (int)(eRandState >> 16) % (snd->volumeSpread * 4 + 1) - snd->volumeSpread * 2;
        }
        volume += 64;
        int pitchIndex = snd->pitch + 64;
        if (volume < 0)
            volume = 0;
        if (pitchIndex < 0)
            pitchIndex = 0;
        if (volume >= 128)
            volume = 127;
        if (pitchIndex >= 128)
            pitchIndex = 127;
        float vol = pitchTab[volume];
        float rate = pitchTab[pitchIndex];
        if (snd->pitchSpread > 0) {
            eRandState = eRandState * 0x19660D + 0x3C6EF35F;
            rate *= powf(1.0594631f, (float)((int)(eRandState >> 16) % (snd->pitchSpread * 16) - snd->pitchSpread * 8) * 0.125f);
        }
        float delay;
        if (snd->delaySpread != 0) {
            eRandState = eRandState * 0x19660D + 0x3C6EF35F;
            delay = (float)((int)(eRandState >> 16) % (snd->delaySpread + 1)) * 0.016666666f;
        } else {
            delay = 0.0f;
        }
        soundPlaySound((_vagHeader *)vag, at, rate, vol * groupVolumeScale[group], delay);
    }
}

extern void (*specialHandler)(int, Point3);

// Plays the sound events first..end-1 of an animation. The events of a random-choice group (1..6) are alternatives: one
// of them is picked with equal chance, the others are skipped; negative sound numbers go to the special handler.
void playSoundGroup(AnimationHeader *h, int first, int end, Point3 *at)
{
    signed char played = 0;
    for (int i = first; i < end; i++) {
        animSound *e = &((animSound *)(char *)h->events)[i];
        if ((unsigned char)(e->group - 1) < 6) {
            if ((played >> e->group) & 1)
                continue;
            int n = 1;
            for (int j = i + 1; j < end; j++) {
                if (((animSound *)(char *)h->events)[j].group == e->group)
                    n++;
            }
            eRandState = eRandState * 0x19660D + 0x3C6EF35F;
            if (1.0f / (float)n < (float)(int)(eRandState >> 16) * (1.0f / 65536.0f))
                continue;
            played |= 1 << e->group;
        }
        if (e->sound >= 0) {
            animPlaySound(h->sounds[e->sound].arg, at, e, (unsigned char)h->soundGroup);
        } else if (e->sound < -1) {
            if (specialHandler)
                specialHandler(e->sound, *at);
        }
    }
}

int extractRotation(Quat *q)
{
    float x = q->x;
    float y = q->y;
    float z = q->z;
    float w = q->w;
    float s = 2.0f * (x * y + z * w);
    int heading = iatan2(s, x * x - y * y - z * z + w * w);
    Quat undo;
    makeQuaternion(&undo, (short)-heading, 0.0f, 0.0f, 1.0f);
    quatMul(q, &undo, q);
    return heading;
}

// Puts the newest slot at a random position of its animation.
void animRandomizeTime(AnimationState *a)
{
    if (a->count) {
        int last = a->count - 1;
        animComponent *s = &a->slots[last];
        eRandState = eRandState * 0x19660D + 0x3C6EF35F;
        s->position = (float)(int)(eRandState >> 16) *(1.0f / 65536.0f) * (float)((AnimationHeader *)s->anim)->length;
        syncFrame(s);
    }
}

// Puts the newest slot at the position of the one before it (the start if that is past its end).
void animMatchTime(AnimationState *a)
{
    if (a->count >= 2) {
        int last = a->count - 1;
        animComponent *s = &a->slots[last];
        s->position = (s - 1)->position;
        if ((float)((AnimationHeader *)s->anim)->length <= s->position)
            s->position = 0.0f;
        syncFrame(s);
    }
}

// Jumps the newest slot to its end at full blend.
void animSetToEndFullyBlended(AnimationState *a)
{
    if (a->current) {
        int *cur = a->current;
        a->current = 0;
        *(AnimationState **)&cur[0x610 / 4] = 0;
    }
    if (a->count) {
        int last = a->count - 1;
        animComponent *s = &a->slots[last];
        float one = 1.0f;
        s->weightIn = one;
        s->weightOut = one;
        s->position = (float)((AnimationHeader *)s->anim)->length;
    }
}

float animGetVolumeScale(int group, int variance)
{
    int range = variance * 2;
    int offset = 0;

    if (variance > 0) {
        eRandState = eRandState * 0x19660D + 0x3C6EF35F;
        offset = (int)(eRandState >> 16) % (range + 1) - range;
    }
    offset += 64;
    if (offset < 0)
        offset = 0;
    if (offset >= 128)
        offset = 127;
    float v = pitchTab[offset];
    v *= groupVolumeScale[group];
    if (v < 0.0f)
        v = 0.0f;
    if (v > 1.0f)
        v = 1.0f;
    return v;
}

// Index of the first slot with any of `flags` set, or -1000000000 (no slot).
int animFindComponentWithFlags(AnimationState *a, int flags)
{
    for (int i = 0; i < a->count; i++) {
        if (a->slots[i].flags & flags)
            return i;
    }
    return -1000000000;
}

// (the float literals, 0.99999995f among them, are placed at retail's pool addresses by tools/place_data.py)
// Every 16th frame the volume scale of the 300 sound groups goes back to its default (just under 1), with a few
// groups quieter: 0.9 (10, 14, 21, 31..34, 43), 0.85 (5, 18, 40), 0.8 (12) and 0.65 (72).
void animFrame(void)
{
    if (drawFrameNm & 15)
        return;
    const float full = 0.99999995f;
    groupVolumeScale[12] = 0.8f;
    groupVolumeScale[0] = full; groupVolumeScale[1] = full; groupVolumeScale[2] = full; groupVolumeScale[3] = full;
    groupVolumeScale[4] = full; groupVolumeScale[5] = 0.85f;
    groupVolumeScale[6] = full; groupVolumeScale[7] = full; groupVolumeScale[8] = full; groupVolumeScale[9] = full;
    groupVolumeScale[10] = 0.9f; groupVolumeScale[11] = full; groupVolumeScale[13] = full; groupVolumeScale[14] = 0.9f;
    groupVolumeScale[15] = full; groupVolumeScale[16] = full; groupVolumeScale[17] = full; groupVolumeScale[18] = 0.85f;
    groupVolumeScale[19] = full; groupVolumeScale[20] = full; groupVolumeScale[21] = 0.9f;
    groupVolumeScale[22] = full; groupVolumeScale[23] = full; groupVolumeScale[24] = full; groupVolumeScale[25] = full;
    groupVolumeScale[26] = full; groupVolumeScale[27] = full; groupVolumeScale[28] = full; groupVolumeScale[29] = full;
    groupVolumeScale[30] = full; groupVolumeScale[31] = 0.9f; groupVolumeScale[32] = 0.9f; groupVolumeScale[33] = 0.9f;
    groupVolumeScale[34] = 0.9f;
    groupVolumeScale[35] = full; groupVolumeScale[36] = full; groupVolumeScale[37] = full; groupVolumeScale[38] = full;
    groupVolumeScale[39] = full; groupVolumeScale[40] = 0.85f; groupVolumeScale[41] = full; groupVolumeScale[42] = full;
    groupVolumeScale[43] = 0.9f;
    groupVolumeScale[44] = full; groupVolumeScale[45] = full; groupVolumeScale[46] = full; groupVolumeScale[47] = full;
    groupVolumeScale[48] = full; groupVolumeScale[49] = full; groupVolumeScale[50] = full; groupVolumeScale[51] = full;
    groupVolumeScale[52] = full; groupVolumeScale[53] = full; groupVolumeScale[54] = full; groupVolumeScale[55] = full;
    groupVolumeScale[56] = full; groupVolumeScale[57] = full; groupVolumeScale[58] = full; groupVolumeScale[59] = full;
    groupVolumeScale[60] = full; groupVolumeScale[61] = full; groupVolumeScale[62] = full; groupVolumeScale[63] = full;
    groupVolumeScale[64] = full; groupVolumeScale[65] = full; groupVolumeScale[66] = full; groupVolumeScale[67] = full;
    groupVolumeScale[72] = 0.65f;
    groupVolumeScale[68] = full; groupVolumeScale[69] = full; groupVolumeScale[70] = full; groupVolumeScale[71] = full;
    groupVolumeScale[73] = full; groupVolumeScale[74] = full; groupVolumeScale[75] = full; groupVolumeScale[76] = full;
    groupVolumeScale[77] = full; groupVolumeScale[78] = full; groupVolumeScale[79] = full; groupVolumeScale[80] = full;
    groupVolumeScale[81] = full; groupVolumeScale[82] = full; groupVolumeScale[83] = full; groupVolumeScale[84] = full;
    groupVolumeScale[85] = full; groupVolumeScale[86] = full; groupVolumeScale[87] = full; groupVolumeScale[88] = full;
    groupVolumeScale[89] = full; groupVolumeScale[90] = full; groupVolumeScale[91] = full; groupVolumeScale[92] = full;
    groupVolumeScale[93] = full; groupVolumeScale[94] = full; groupVolumeScale[95] = full; groupVolumeScale[96] = full;
    groupVolumeScale[97] = full; groupVolumeScale[98] = full; groupVolumeScale[99] = full; groupVolumeScale[100] = full;
    groupVolumeScale[101] = full; groupVolumeScale[102] = full; groupVolumeScale[103] = full; groupVolumeScale[104] = full;
    groupVolumeScale[105] = full; groupVolumeScale[106] = full; groupVolumeScale[107] = full; groupVolumeScale[108] = full;
    groupVolumeScale[109] = full; groupVolumeScale[110] = full; groupVolumeScale[111] = full; groupVolumeScale[112] = full;
    groupVolumeScale[113] = full; groupVolumeScale[114] = full; groupVolumeScale[115] = full; groupVolumeScale[116] = full;
    groupVolumeScale[117] = full; groupVolumeScale[118] = full; groupVolumeScale[119] = full; groupVolumeScale[120] = full;
    groupVolumeScale[121] = full; groupVolumeScale[122] = full; groupVolumeScale[123] = full; groupVolumeScale[124] = full;
    groupVolumeScale[125] = full; groupVolumeScale[126] = full; groupVolumeScale[127] = full; groupVolumeScale[128] = full;
    groupVolumeScale[129] = full; groupVolumeScale[130] = full; groupVolumeScale[131] = full; groupVolumeScale[132] = full;
    groupVolumeScale[133] = full; groupVolumeScale[134] = full; groupVolumeScale[135] = full; groupVolumeScale[136] = full;
    groupVolumeScale[137] = full; groupVolumeScale[138] = full; groupVolumeScale[139] = full; groupVolumeScale[140] = full;
    groupVolumeScale[141] = full; groupVolumeScale[142] = full; groupVolumeScale[143] = full; groupVolumeScale[144] = full;
    groupVolumeScale[145] = full; groupVolumeScale[146] = full; groupVolumeScale[147] = full; groupVolumeScale[148] = full;
    groupVolumeScale[149] = full; groupVolumeScale[150] = full; groupVolumeScale[151] = full; groupVolumeScale[152] = full;
    groupVolumeScale[153] = full; groupVolumeScale[154] = full; groupVolumeScale[155] = full; groupVolumeScale[156] = full;
    groupVolumeScale[157] = full; groupVolumeScale[158] = full; groupVolumeScale[159] = full; groupVolumeScale[160] = full;
    groupVolumeScale[161] = full; groupVolumeScale[162] = full; groupVolumeScale[163] = full; groupVolumeScale[164] = full;
    groupVolumeScale[165] = full; groupVolumeScale[166] = full; groupVolumeScale[167] = full; groupVolumeScale[168] = full;
    groupVolumeScale[169] = full; groupVolumeScale[170] = full; groupVolumeScale[171] = full; groupVolumeScale[172] = full;
    groupVolumeScale[173] = full; groupVolumeScale[174] = full; groupVolumeScale[175] = full; groupVolumeScale[176] = full;
    groupVolumeScale[177] = full; groupVolumeScale[178] = full; groupVolumeScale[179] = full; groupVolumeScale[180] = full;
    groupVolumeScale[181] = full; groupVolumeScale[182] = full; groupVolumeScale[183] = full; groupVolumeScale[184] = full;
    groupVolumeScale[185] = full; groupVolumeScale[186] = full; groupVolumeScale[187] = full; groupVolumeScale[188] = full;
    groupVolumeScale[189] = full; groupVolumeScale[190] = full; groupVolumeScale[191] = full; groupVolumeScale[192] = full;
    groupVolumeScale[193] = full; groupVolumeScale[194] = full; groupVolumeScale[195] = full; groupVolumeScale[196] = full;
    groupVolumeScale[197] = full; groupVolumeScale[198] = full; groupVolumeScale[199] = full; groupVolumeScale[200] = full;
    groupVolumeScale[201] = full; groupVolumeScale[202] = full; groupVolumeScale[203] = full; groupVolumeScale[204] = full;
    groupVolumeScale[205] = full; groupVolumeScale[206] = full; groupVolumeScale[207] = full; groupVolumeScale[208] = full;
    groupVolumeScale[209] = full; groupVolumeScale[210] = full; groupVolumeScale[211] = full; groupVolumeScale[212] = full;
    groupVolumeScale[213] = full; groupVolumeScale[214] = full; groupVolumeScale[215] = full; groupVolumeScale[216] = full;
    groupVolumeScale[217] = full; groupVolumeScale[218] = full; groupVolumeScale[219] = full; groupVolumeScale[220] = full;
    groupVolumeScale[221] = full; groupVolumeScale[222] = full; groupVolumeScale[223] = full; groupVolumeScale[224] = full;
    groupVolumeScale[225] = full; groupVolumeScale[226] = full; groupVolumeScale[227] = full; groupVolumeScale[228] = full;
    groupVolumeScale[229] = full; groupVolumeScale[230] = full; groupVolumeScale[231] = full; groupVolumeScale[232] = full;
    groupVolumeScale[233] = full; groupVolumeScale[234] = full; groupVolumeScale[235] = full; groupVolumeScale[236] = full;
    groupVolumeScale[237] = full; groupVolumeScale[238] = full; groupVolumeScale[239] = full; groupVolumeScale[240] = full;
    groupVolumeScale[241] = full; groupVolumeScale[242] = full; groupVolumeScale[243] = full; groupVolumeScale[244] = full;
    groupVolumeScale[245] = full; groupVolumeScale[246] = full; groupVolumeScale[247] = full; groupVolumeScale[248] = full;
    groupVolumeScale[249] = full; groupVolumeScale[250] = full; groupVolumeScale[251] = full; groupVolumeScale[252] = full;
    groupVolumeScale[253] = full; groupVolumeScale[254] = full; groupVolumeScale[255] = full; groupVolumeScale[256] = full;
    groupVolumeScale[257] = full; groupVolumeScale[258] = full; groupVolumeScale[259] = full; groupVolumeScale[260] = full;
    groupVolumeScale[261] = full; groupVolumeScale[262] = full; groupVolumeScale[263] = full; groupVolumeScale[264] = full;
    groupVolumeScale[265] = full; groupVolumeScale[266] = full; groupVolumeScale[267] = full; groupVolumeScale[268] = full;
    groupVolumeScale[269] = full; groupVolumeScale[270] = full; groupVolumeScale[271] = full;
    groupVolumeScale[272] = full; groupVolumeScale[273] = full; groupVolumeScale[274] = full; groupVolumeScale[275] = full;
    groupVolumeScale[276] = full; groupVolumeScale[277] = full; groupVolumeScale[278] = full; groupVolumeScale[279] = full;
    groupVolumeScale[280] = full; groupVolumeScale[281] = full; groupVolumeScale[282] = full; groupVolumeScale[283] = full;
    groupVolumeScale[284] = full; groupVolumeScale[285] = full; groupVolumeScale[286] = full; groupVolumeScale[287] = full;
    groupVolumeScale[288] = full; groupVolumeScale[289] = full; groupVolumeScale[290] = full; groupVolumeScale[291] = full;
    groupVolumeScale[292] = full; groupVolumeScale[293] = full; groupVolumeScale[294] = full; groupVolumeScale[295] = full;
    groupVolumeScale[296] = full; groupVolumeScale[297] = full; groupVolumeScale[298] = full;
    groupVolumeScale[299] = full;
}

AnimFrame frameStates[150];
