// AntTrap::msg_run (main/GothTrap), on its own.
#define ANTTRAP_RUN             // its destructor in gothtrap.h
#include "gothtrap.h"
#include "creature.h"

float gameDifficultyScale();
void animAddTransitionTo(AnimationState *a, AnimationHeader *h, float t, int mode);

// While it is shut it hurts everything in it; open, it looks twice a second whether somebody stands in it.
void AntTrap::msg_run()
{
    AutoProp::msg_run();
    if (fC0 & 1) {
        GameObject *found[128];
        Point3 lo(pos.x - radius, pos.y - radius, pos.z - radius);
        Point3 hi(pos.x + radius, pos.y + radius, pos.z + radius);
        objectFindInBox(lo, hi, found, 128);
        for (int i = 0;; i++) {
            if (!found[i])
                break;
            if (found[i]->flags & 8)
                continue;
            float damage = gameDifficultyScale() * 2.0f;
            gameAttackResolver(found[i], this, damage, damage, 10000, 0, 0, 8, 0, false);
        }
    }
    if (frameNm % 30 == 0 && (anim.status & 0x80)) {
        GameObject *found[128];
        Point3 lo(pos.x - radius, pos.y - radius, pos.z - radius);
        Point3 hi(pos.x + radius, pos.y + radius, pos.z + radius);
        objectFindInBox(lo, hi, found, 128);
        for (int i = 0; found[i]; i++) {
            if (!(found[i]->flags & 0x20))
                continue;
            if (found[i]->flags & 8)
                continue;
            animAddTransitionTo(&anim, trapAnim, 0.1f, 6);
        }
    }
}

// The particles of the unit.
#include "particle.h"
ParticleDef FireParticle(205, 204, 99, 5, 129, 20, 74, 4, 19.0f, 32.0f, 1.35f, 1, 1, 6, 0);
ParticleDef HateGateParticle(227, 204, 95, 8, 100, 56, 26, 6, 10.0f, 15.0f, 0.5f, 3, 1, 11, 0);
