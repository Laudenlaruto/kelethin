// SpellCharge::run and hitSomething (unit main/SkillCharge), on their own: the constructor's file declares the creatures by hand.
#include "skillbase.h"
#include "net.h"
#include "light.h"
#include "player.h"
#include "playergold.h"
#include "insphere.h"
#include "particle.h"
#include "vec.h"
#include "balance.h"

float icos(int a);
float isin(int a);
void P_ExtendTrail(int id, Point3 p);
void playerPlaySound(int who, int sound);
void gameSetCameraShake(float amount, bool quiet);
void addEffect(int kind, Point3 at);
extern ParticleDef chargeHeat, chargeParticle, chargeHit;


inline float randf(Spell *s) { return (float)(int)s->eRand() * 0.0000152587890625f; }

// Three quarters of a second long the caster runs with ten trails before him and glows. Then, or when he has run into something, it ends;
// the impact throws him back.
void SpellCharge::run(Point3 p, short heading)
{
    if (hit || frameNm - startFrame > 45.0f) {
        Player *c = (Player *)caster;
        if (c->flags & 0x40) {
            if (hit) {
                c->action = PLAYER_STUNNED;
                c->animation.slots[3].weightOutStep = -0.05833333f;
                playerPlaySound(c->slot, 12);
                animAddOneShot(&c->animation, (AnimationHeader *)c->resources[player[c->slot].animSet * 13 + 15].anim, 0.1f, 0.1f, 10);
                c->msg_hurt(2.0f, c, 0);
            } else {
                c->action = PLAYER_IDLE;
            }
        }
        delete this;
    } else {
        Point3 at, ahead;
        ahead.x = icos(caster->heading) * 10.0f;
        ahead.y = isin(caster->heading) * 10.0f;
        for (int i = 0; i < 10; i++) {
            at = caster->pos + Point3(ahead.x, ahead.y, i * 5.9999996f + 12.0f);
            P_ExtendTrail(trail[i], at);
        }
        _modelHeader *model = ((Creature *)caster)->getModel();
        int points = modelGetNmShadowPoints(model);
        Point3 v;
        float spin;
        for (int i = 0; i < 4; i++) {
            modelGetShadowPos(model, &((Creature *)caster)->animation, caster->pos, caster->heading, (int)eRand() % points, &at, &spin, 0, 1.0f);
            v = randomPoint(this) * 13.0f;
            P_AddParticle(&chargeHeat, &at, &v, 0.0f);
        }
        for (int i = 0; i < 11; i++) {
            modelGetShadowPos(model, &((Creature *)caster)->animation, caster->pos, caster->heading, (int)eRand() % points, &at, &spin, 0, 1.0f);
            v = randomPoint(this) * 10.0f;
            P_AddParticle(&chargeParticle, &at, &v, 0.0f);
        }
        *(Point3 *)&light.x = caster->pos + Point3(0.0f, 0.0f, 60.0f);
        lightUpdatePosition(&light);
    }
}

// Only the first thing he runs into counts. A wall throws up dust; anything else is hurt, and so is whoever stands around it within the
// reach of the rank, with two rings of particles.
void SpellCharge::hitSomething(GameObject *other)
{
    if (!hit) {
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_bw_bull_hit.anm"), caster, 1.0f);
        gameSetCameraShake(10.0f, false);
        if (!other) {
            for (int i = 0; i < 8; i++) {
                Point3 at;
                at.x = caster->pos.x - 6.0f + (int)(eRand() % 12);
                at.y = caster->pos.y - 6.0f + (int)(eRand() % 12);
                at.z = caster->pos.z + 36.0f - 36.0f + (int)(eRand() % 72);
                addEffect(2, at);
            }
        } else {
            Point3 at, v;
            int r = rank;
            int damage = skill->evaluateRampAtRank(0, r);
            int reach = skill->evaluateRampAtRank(2, r) * 12;
            if (other->flags & 0x40) {
                other->msg_hurt(0.0f, caster, 0x40000);
            } else {
                float least = strengthDamage(damage, ((Creature *)caster)->isEnemy(other) ? caster : 0);       // not for a friend's skeleton in the way
                gameAttackResolver(other, caster, least, least + least * randf(this) * 0.2f, 100000, 0, 0, 0x8C040, 0, false);
            }
            if (reach) {
                Point3 lo(caster->pos.x - reach, caster->pos.y - reach, caster->pos.z - reach);
                Point3 hi(caster->pos.x + reach, caster->pos.y + reach, caster->pos.z + reach);
                GameObject *found[128];
                objectFindInBox(lo, hi, found, 128);
                damage = skill->evaluateRampAtRank(1, r);
                for (int i = 0; found[i]; i++) {
                    if (found[i] != caster && found[i] != other && !(found[i]->flags & 8)) {
                        if (found[i]->flags & 0x40) {
                            found[i]->msg_hurt(0.0f, caster, 0x40000);
                        } else {
                            float least = strengthDamage(damage, ((Creature *)caster)->isEnemy(found[i]) ? caster : 0);
                            gameAttackResolver(found[i], caster, least, least + least * randf(this) * 0.2f, 100000, 0, 0, 0x8C040, 0, false);
                        }
                    }
                }
                for (int a = 0; a < 0x10000; a += 500) {
                    at.x = caster->pos.x + icos(a) * reach;
                    at.y = caster->pos.y + isin(a) * reach;
                    at.z = caster->pos.z + 5.0f;
                    v = randomPoint(this) * 10.0f;
                    v.z = randf(this) * 5.0f + 10.0f;
                    P_AddParticle(&chargeHit, &at, &v, 0.0f);
                    at.x = caster->pos.x + icos(a) * reach * 0.5f;
                    at.y = caster->pos.y + isin(a) * reach * 0.5f;
                    P_AddParticle(&chargeHit, &at, &v, 0.0f);
                }
            }
        }
        hit = 1;
    }
}
