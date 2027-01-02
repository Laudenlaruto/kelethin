// SpellShieldBash::run (unit main/SkillShieldBash), on its own: SpellShieldBash is declared here from what the function reads.
#include "skillbase.h"
#include "spells.h"
#include "player.h"
#include "gameobject.h"
#include "pad.h"
#include "vec.h"
#include "balance.h"

extern unsigned int syncRandState;

extern struct pad pad[];
extern char netForceLocalUpdate;
void modelGetCharAttachmentPos(_modelHeader *m, Point3 at, short heading, AnimationState *anim, int n, Point3 *pos,
                               Point3 *dir, float scale);
void objectGetSortedCreatureList(Point3 at, short heading, float range, float cone, ListHead *out, Creature *except);
void objectGetListInRadius(Point3 at, short heading, float radius, ListHead *out);
int netPlayerIsLocal(int player);

// The bash swings with the animation. When it lands it hits up to evaluateRampAtRank(3) creatures in front, stunning the ones
// that fail the roll, and lights the spot; if it reaches nobody, it hits the first one standing close. When the
// animation ends the spell removes itself.
void SpellShieldBash::run(Point3 p, short heading)
{
    Player *pl = (Player *)caster;
    ListHead found;
    Point3 tip;
    ListNode *n;
    int ev = pl->playerAdvanceAnimation(1.0f);
    pl->playerMove(3, &pad[pl->slot], 0);
    if (target)
        pl->turnToFace(0, target->pos);
    if (ev & 2)
        struck = 1;
    if (hit == 0) {
        if (struck) {
            int lo, hi;
            int flags = 0x80000;
            int maxHits = skill->evaluateRampAtRank(3, rank);
            int chance = skill->evaluateRampAtRank(1, rank);
            int time = skill->evaluateRampAtRank(2, rank) * 60;
            if (rank >= 16)
                flags = 0x200000;
            else if (rank < 6)
                flags = 0x40000;
            modelGetCharAttachmentPos(pl->modelHeader, pl->pos, pl->heading, &pl->animation, 1, &tip, 0, 1.0f);
            objectGetSortedCreatureList(tip, pl->heading, 41.0f, -1.0f, &found, 0);
            int hits = 0;
            for (n = found.first; n && hits < maxHits; n = n->next) {
                Creature *o = (Creature *)n->object;
                if (!(o->flags & 0x01000000)) {
                    skill->getRampDamage(0, rank, 0.2f, 0, &lo, &hi);
                    lo = strengthDamage(lo, pl->isEnemy(o) ? pl : 0);      // not for a friend's skeleton in the way
                    hi = strengthDamage(hi, pl->isEnemy(o) ? pl : 0);
                    gameAttackResolver(o, pl, lo, hi, 100000, 0, 0, flags | 0x40, 0, true);
                    if (o->hitPoints > 0.0f && (int)((unsigned short)syncRand() % 100) + 1 <= chance) {
                        o->stun(time);
                        o->glow.r = o->glow.r2 = 0x3A;
                        o->glow.g = o->glow.g2 = 0x9B;
                        o->glow.b = o->glow.b2 = 0x9A;
                        o->glow.a = 0x48;
                    } else {
                        o->glow.r = o->glow.r2 = 100;
                        o->glow.g = o->glow.g2 = 100;
                        o->glow.b = o->glow.b2 = 0x40;
                        o->glow.a = 0x40;
                    }
                    if (hit == 0)
                        new (blockAlloc(sizeof(LightEffect))) LightEffect(o->pos + Point3(0.0f, 0.0f, 64.0f), 161.0f, 138.0f, 64.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 180.0f, 60.0f, 0.5f, 0.504999f, 0, 0);
                    hits++;
                    hit = 1;
                }
            }
            if (hit == 0) {
                objectGetListInRadius(pl->pos, pl->heading, 41.0f, &found);
                for (n = found.first; n; n = n->next) {
                    Creature *o = (Creature *)n->object;
                    if (o->flags & 0x01000000)
                        continue;
                    if (o->flags & 0x01000060)
                        continue;
                    skill->getRampDamage(0, rank, 0.2f, 0, &lo, &hi);
                    lo = strengthDamage(lo, pl);
                    hi = strengthDamage(hi, pl);
                    gameAttackResolver(o, pl, lo, hi, 100000, 0, 0, flags | 0x40, 0, true);
                    hit = 1;
                    break;
                }
            }
            hit = 1;
        } else {
            doEffect();
        }
    }
    if (!(pl->animation.status & 0x10) || pl->cutShort) {
        pl->action = PLAYER_IDLE;
        delete this;
        return;
    }
    if (netPlayerIsLocal(pl->slot))
        netForceLocalUpdate = 60;
}
