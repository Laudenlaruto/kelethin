// NPC::msg_run (main/NPC), on its own.
#include "gameobject.h"
#include "creature.h"
#include "insphere.h"
#include "vec.h"
#include "vehicle.h"

void modelGetCharAttachmentPos(_modelHeader *m, Point3 pos, short heading, AnimationState *a, int which, Point3 *at, Point3 *dir, float speed);
extern "C" int strcmp(const char *a, const char *b);
extern "C" int strcasecmp(const char *a, const char *b);
void objectUpdateInGrid(GameObject *o);
extern char levelName[];        // (the short name of the level at 0x51)
extern ParticleDef kingParticle;


inline double magnitude(double d) { return d < 0.0 ? -d : d; }

// Byte-identical with the `* 1.0f` in the king's sparkle below, and not without it (296 instead of 303 instructions). Retail copies the random point once
// more, float by float (0x232528 to 0x23254C: sp+0x80 to sp+0x70), before it adds it: the multiplication by a size of 1, beside the one by 12 above, which the
// compiler has dropped. The point `v` is not used in retail either (sp+0x40 is written and never read).
// Someone of the towns: he rides (vehicle) or walks about when he may, and stands still where he is pushed. The king sparkles.
// Accepted by the project's owner, 2026-12-28.
void NPC::msg_run()
{
    everyFrame(model);
    if (!strcasecmp(f42C, "firiona") && strcasecmp(levelName + 0x51, "airhub")) {
        glow.g = glow.r = 50;
        glow.b = 154;
        glow.a = 83;
    }
    if (!vehicle && !objectActivationCheck(600))
        return;
    creatureAdvanceAnimation(1.0f);
    if (vehicle) {
        vehicle->GetNPCPosition(&pos, &heading);
        objectUpdateInGrid(this);
    } else {
        switch (state) {
        case 0:
            if (flags64 & 0x8000000)
                setState(1);
            break;
        case 1: {
            int speed = (int)moveSpeed;
            if (magnitude(vel.x) > 0.5 || magnitude(vel.y) > 0.5)
                moveSpeed = 0.0f;
            smartWander();
            moveSpeed = speed;
            break;
        }
        case 3:
            break;
        }
    }
    if (!strcmp(lumpName, "we_king.lmp")) {
        Point3 at, dir;
        modelGetCharAttachmentPos(model, pos, heading, &animation, 0, &at, &dir, speedScale);
        if (!(eRand() & 3)) {
            Point3 v = randomPoint(this) * 12.0f;
            v += dir;
            at += randomPoint(this) * 1.0f;
            P_AddParticle(&kingParticle, &at, &dir, 0.0f);
        }
    }
}
