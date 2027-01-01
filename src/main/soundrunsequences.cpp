// runSequences (unit main/soundFlushCommandBuffer), on its own: the sequence and channel records are typed here only.
#include "../ptrint.h"
struct SV {
    int x, y, z;
};

struct SeqRow {                 // 0x1C bytes
    int key;
    char pad04[0x18];
};

struct SeqInfo {
    char pad00[0x38];
    FILE_POINTER(SeqRow) rows;  // 0x38
    char pad3C[4];
    int f40;
};

struct SeqSub {
    SeqInfo *info;
    void *frame;
    char pad08[0x10];
    float f18;
    char pad1C[2];
    short idx;                  // 0x1E
};

struct SeqSrc {
    void *pad00[3];
    struct {
#ifdef FAYDARK_PC
        void *table;            // of the virtual functions, which stands first here
#endif
        void *pad00[3];
        int flags;
        SV v;                   // 0x10
    } *v;
};

struct SeqEnt {                 // 0x4C bytes
    void *current;
    signed char active;         // 0x04
    char pad05;
    unsigned short flags;       // 0x06
    SeqSub s;                   // 0x08
    SeqSrc *x28;
    SV v2C;
    unsigned short x38;
    signed char f3A;
    signed char f3B;
    signed char f3C;
    char pad3D[3];
    float f40;
    char pad44[0x4C - 0x44];
};

struct SeqChan {                // 0x14 bytes
    void *sound;
    unsigned short flags;       // 0x04
    short a;                    // 0x06
    short b;                    // 0x08
    char pad0A[0x14 - 10];
};

extern SeqEnt sequence[];
extern SeqChan channelInfo[];
extern SV worldCameraPos;
extern int sequenceInProgress;
extern float sequenceVolume;

int gameIsPaused(void);
void soundStopSound(int id);
struct AnimationState;
struct Point3;
struct Point2;
void animAdvanceAnimation(AnimationState *s, Point3 *pos, Point2 *a, short *b);

// Steps every active sequence: finished ones are switched off (and their channels stopped), the others are advanced at their position.
void runSequences(void)
{
    int i, j;
    int r = gameIsPaused();
    for (i = 0; i < 0x20; i++) {
        SeqEnt *e = &sequence[i];
        if (e->active == 0)
            continue;
        if (e->f3C == 0) {
            SeqSub *s = &e->s;
            SeqRow *rows = s->info->rows;
            if (rows == 0 || rows[s->idx].key == 0x7FFFFFFF || (e->flags & 0x80)) {
                e->active = 0;
                for (j = 0; j < 0x2B; j++) {
                    SeqChan *t = &channelInfo[j];
                    if (t->flags & 4) {
                        if (t->flags & 0x10) {
                            if (t->a == i) {
                                if (t->b == e->x38)
                                    soundStopSound(j);
                            }
                        }
                    }
                }
                continue;
            }
        } else {
            SeqSub *s = &e->s;
            if ((float)s->info->f40 < s->f18)
                s->f18 = 0.0f;
        }
        if (r == 0 || e->f3B != 0) {
            if (e->x28)
                e->v2C = e->x28->v->v;
            if (e->f3A)
                e->v2C = worldCameraPos;
            sequenceVolume = e->f40;
            sequenceInProgress = i;
            animAdvanceAnimation((AnimationState *)e, (Point3 *)&e->v2C, 0, 0);
        }
    }
    sequenceInProgress = -1;
    sequenceVolume = 1.0f;
}
