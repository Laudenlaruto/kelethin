// MultiFireProjectile (main/MultiFireProjectile).
#include "skillobjects.h"
#include "vec.h"
#include "insphere.h"

void P_DeleteTrail(int id);

// Ends the projectile once; a hit sounds off on ice (in the ice levels) or stone.
void MultiFireProjectile::terminate(int hit)
{
    if (!done) {
        P_DeleteTrail(trail);
        if (hit) {
            char name[0x40];
            if (levelFlags & 0x40000) {
                sprintf(name, "impct_mtl_ice%d.anm", (eRand() & 3) + 1);
                addEffect(8, pos);
            } else {
                sprintf(name, "impct_mtl_stone%d.anm", (eRand() & 3) + 1);
                addEffect(2, pos);
            }
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), this, 1.0f);
        }
        objectAddToDeleteList(this);
        done = 1;
    }
}

void P_ExtendTrail(int id, Point3 p);
extern ParticleDef trailSpark asm("trail_008D7040");

// Flies one step trailing a ribbon; ends on a hit or after 600 frames, otherwise sprays ten sparks.
void MultiFireProjectile::msg_run()
{
    if (done)
        return;
    P_ExtendTrail(trail, pos);
    age++;
    int hit = move(vel) & 1;
    if (hit) {
        terminate(hit);
        return;
    }
    if (age >= 0x259) {
        terminate(0);
        return;
    }
    for (int i = 0; i < 10; i++) {
        Point3 vel;
        Point3 at;
        vel = randomPoint(this) * 8.0f;
        at = pos + vel * ((float)(int)eRand() * 0.0000152587890625f);
        P_AddParticle(&trailSpark, &at, &vel, 0.0f);
    }
}

#include "creature.h"
#include "net.h"
#include "player.h"

inline float randf(GameObject *o) { return (float)(int)o->eRand() * 0.0000152587890625f; }

// To the nearest int. The argument is evaluated twice.
#define ROUND(x) ((int)((x) >= 0.0f ? (x) + 0.5f : (x) - 0.5f))
// The same with the sign asked for on both sides: retail's order of the two arms for `most` (0x002A1870 to 0x002A18BC) needs the second question, which dissolves.
#define ROUND_SIGNED(x) ((x) >= 0.0f ? (int)((x) + 0.5f) : (x) < 0.0f ? (int)((x) - 0.5f) : 0)
// One arrow of the fan. A player's arrows share the damage of his bow among them and spare the players and their pets; those of the
// other creatures hurt their enemies for the damage of the rank and up to a fifth more.
void MultiFireProjectile::msg_collision(GameObject *other)
{
    if (!owner.first)
        return;
    int least, most;
    if (((GameObject *)owner.first->object)->flags & 0x40) {
        if (other->flags & 0x1000040)
            return;
        if ((other->flags & 0x20) && (((Creature *)other)->flags64 & 0x4000000))
            return;
        float scale = skill->evaluateRampAtRank(0, level, &owner) * 0.01f;
        scale /= skill->evaluateRampAtRank(2, level);
        least = ROUND(player[((Player *)owner.first->object)->slot].damageMin * scale);
        most = ROUND_SIGNED(player[((Player *)owner.first->object)->slot].damageMax * scale);
    } else {
        if (!((Creature *)owner.first->object)->isEnemy(other))
            return;
        least = skill->evaluateRampAtRank(0, level, &owner);
        most = least + ROUND(least * 0.2f * randf(this));
    }
    gameAttackResolver(other, (GameObject *)owner.first->object, least, most, 100000, 0, 0, 0x40000, 0, false);
    terminate(2);
}
