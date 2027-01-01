// UndeadKnightClone::msg_draw (main/UndeadKnight), on its own.
#include "gameobject.h"
#include "creature.h"
#include "monsters.h"
#include "vec.h"

void modelGetCharAttachmentPos(_modelHeader *m, Point3 pos, short heading, AnimationState *a, int which, Point3 *at, Point3 *dir, float speed);
void modelGetCharAttachmentMatrix(_modelHeader *m, Point3 at, short heading, AnimationState *anim, int n, Matrix34 *out, float scale);
extern unsigned int asyncRandState;
extern _texture *haloTexture5;

inline Point3 scaled(Point3 p, float s) { return Point3(p.x * s, p.y * s, p.z * s); }

inline int asyncRand()
{
    asyncRandState = asyncRandState * 0x19660D + 0x3C6EF35F;
    return asyncRandState >> 16;
}

inline float asyncRandf() { return asyncRand() * 0.0000152587890625f; }

inline void asyncInSphere(Point3 *p)
{
    do {
        p->x = asyncRandf() * 2.0f - 1.0f;
        p->y = asyncRandf() * 2.0f - 1.0f;
        p->z = asyncRandf() * 2.0f - 1.0f;
    } while (p->x * p->x + p->y * p->y + p->z * p->z > 1.0f);
}

// The clone is a swarm of 64 dark dots round him, each pushed about at random and drawn back when it gets too far; his two weapons are drawn while he has
// them.
void UndeadKnightClone::msg_draw()
{
    for (int i = 0; i < 64; i++) {
        Point3 push, at;
        asyncInSphere(&push);
        push *= 1.5f;
        float far = f3C0[i].x * f3C0[i].x + f3C0[i].y * f3C0[i].y + f3C0[i].z * f3C0[i].z;
        float reach = radius * 0.833333f;
        if (far > reach * 6.25f * radius)
            push += scaled(f3C0[i], -0.02f);
        f6C0[i] += push;
        f6C0[i] *= 0.8f;
        f3C0[i] += f6C0[i];
        at = f3C0[i] + pos;
        at.z += height * 0.75f;
        P_FaceSprite(at, 30.0f, 500.0f, 0, 0, 0, 200, haloTexture5, 0, 0);
    }
    if (f9FC) {
        Point3 at;
        modelGetCharAttachmentPos(getModel(), pos, heading, &animation, 0, &at, 0, speedScale);
        Matrix34 mat;
        modelGetCharAttachmentMatrix((_modelHeader *)resources[1].anim, pos, heading, &animation, 0, &mat, speedScale);
        modelDraw((_modelHeader *)resources[22].anim, (_texture *)resources[23].anim, 1, at, &mat, &animation, activeChunks, 0, 0);
    }
    if (fA88) {
        Point3 at;
        modelGetCharAttachmentPos(getModel(), pos, heading, &animation, 1, &at, 0, speedScale);
        Matrix34 mat;
        modelGetCharAttachmentMatrix((_modelHeader *)resources[1].anim, pos, heading, &animation, 1, &mat, speedScale);
        modelDraw((_modelHeader *)resources[24].anim, (_texture *)resources[25].anim, 1, at, &mat, &animation, activeChunks, 0, 0);
    }
}
