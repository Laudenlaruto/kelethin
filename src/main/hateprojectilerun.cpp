// HateProjectile::msg_run (main/Innoruuk), on its own.
#define HATEPROJECTILE_RUN      // declarations in innoruuk.h
#include "skillbase.h"
#include "spells.h"
#include "gameobject.h"
#include "creature.h"
#include "attribute.h"
#include "innoruuk.h"
#include "insphere.h"
#include "light.h"
#include "list.h"
#include "vec.h"

void soundChangeSequenceVolume(int id, float volume);
int P_StartLightning(Point3 from, Point3 to, int width, int chainCount, float amp, float jitter, unsigned int color);
void P_MoveLightning(int id, Point3 from, Point3 to, int alpha, int width);
void *blockAlloc(int size);
extern char D_00485278[];       // "fx.lmp"
extern char D_0046EF60[];       // the sound when it hits the ground
extern ParticleDef hateballParticle, hateballSmokeParticle;
extern float worldDifficulty;
extern Skill *skills[];

inline float randf(GameObject *o) { return (float)(int)o->eRand() * 0.0000152587890625f; }

inline void lightSetRadius(Light *l, float radius)
{
    l->radius = radius;
    l->worldRadius = radius;
    float falloff = 1.0f / (radius * radius);
    l->intensity = falloff;
    l->worldDirZ = falloff;
}

inline void setPoint(Point3 *p, float x, float y, float z)
{
    p->x = x;
    p->y = y;
    p->z = z;
}

// The shock is over: it hit the ground or something that cannot be hurt.
inline void shockStop(HateProjectile *p)
{
    p->f5C = 0;
    p->f181 = 2;
    p->endFrame = frameNm - 150;
    soundPlaySequence((AnimationHeader *)lumpFindResource(D_00485278, D_0046EF60), p, 1.0f);
}

// The volume that is worked out first is not used. Retail shows that it was there: only with the test in front of the call does GCC keep
// the load of the sound id apart and convert `left` before it (the same in ShockProjectile::msg_run).
// ShockProjectile::msg_run for Innoruuk's ball of hate: it falls while it flies, stops at anything that is not a creature, and what it
// hits is hurt and carries the hate effect for three seconds.
void HateProjectile::msg_run()
{
    Point3 lo, hi;
    GameObject *hit = 0;
    int left = endFrame - frameNm + 180;
    float timeLeft = left;
    float volume = timeLeft / 30.0f;          // not used; the 30 is a guess
    if (volume > 1.0f)
        volume = 1.0f;
    soundChangeSequenceVolume(sound, 1.0f);
    pos.x += icos(heading) * f5C * 0.016666666f;
    pos.y += isin(heading) * f5C * 0.016666666f;
    if (f5C)
        pos.z -= 1.0f;
    objectUpdateInGrid(this);
    if (f181 == 0) {
        if (f5C && worldFindHeight(world, pos, 12.0f) > pos.z) {
            shockStop(this);
        } else if ((frameNm & 7) == 0) {
            GameObject *found[512];
            setPoint(&lo, pos.x - 20.0f, pos.y - 20.0f, pos.z - 20.0f);
            setPoint(&hi, pos.x + 20.0f, pos.y + 20.0f, pos.z + 20.0f);
            objectFindInBox(lo, hi, found, 512);
            for (int i = 0; found[i]; i++) {
                if (hits.first) {
                    if (found[i] == this)
                        continue;
                    if (found[i]->flags & 1)
                        continue;
                    if (!(found[i]->flags & 0x20)) {
                        shockStop(this);
                        break;
                    }
                    if (!((Creature *)hits.first->object)->isEnemy(found[i]))
                        continue;
                } else {
                    if (found[i] == this)
                        continue;
                    if (found[i]->flags & 1)
                        continue;
                    if (!(found[i]->flags & 0x20)) {
                        shockStop(this);
                        break;
                    }
                    if (found[i]->flags & 0xD)
                        continue;
                }
                if (dist2D(&pos, &found[i]->pos) < found[i]->radius + 20.0f) {
                    hit = found[i];
                    break;
                }
            }
            if (hit) {
                Point3 at = hit->pos;
                setPoint(&hi, at.x + 600.0f, at.y + 600.0f, at.z + 600.0f);
                setPoint(&lo, at.x - 600.0f, at.y - 600.0f, at.z - 600.0f);
                objectFindInBox(lo, hi, found, 512);
                for (int i = 0; found[i]; i++) {
                    if (hits.first) {
                        if (!((Creature *)hits.first->object)->isEnemy(found[i]))
                            continue;
                    } else {
                        if (!(found[i]->flags & 0x20))
                            continue;
                        if (found[i]->flags & 0xD)
                            continue;
                        if (found[i] == this || found[i] == hit)
                            continue;
                    }
                    listOnewayLink(&candidates, LINKS(found[i]), found[i]);
                }
                listOnewayLink(&candidates, LINKS(hit), hit);
                this->range = 3600.0f;
                chainCount = 0;
                buildShockChainList(&hit->pos);
                int kind = randf(this) < 0.5f ? 0x80040 : 0x40040;
                item::description d;
                int damage = skill->evaluateRampAtRank(0, f180, &hits);
                int most = damage + (int)(damage * 0.2f * randf(this));
                for (ListNode *n = chain.first; n; n = n->next) {
                    if (n->object) {
                        if (anim)
                            soundPlaySequence(anim, this, 1.0f);
                        gameAttackResolver((GameObject *)n->object, 0, damage, most, 100000, 0, 0, kind, &d, false);
                        if (!((Creature *)n->object)->checkIfSpellIsRunning(typeid(SpellHateEffect))) {
                            SpellHateEffect *s = new (blockAlloc(sizeof(SpellHateEffect))) SpellHateEffect(3, (int)worldDifficulty, (Creature *)n->object, 0, skills[30]);
                            ((Creature *)n->object)->addSpell(s);
                        }
                    }
                }
                f181 = 1;
                f5C = 0;
                endFrame = frameNm - 150;
                for (int i = 0; i < chainCount; i++)
                    lightning[i] = -1;
            }
        }
        int fade = 0;
        if (timeLeft <= 30.0f)
            fade = 180 - left * 6;
        *(Point3 *)&light.x = pos;
        lightSetRadius(&light, (int)(isin(frameNm * 6000) * 6.0f) - fade + 120);
        lightUpdatePosition(&light);
    }
    if (f181 == 1) {
        int i = 0;
        for (ListNode *n = chain.first; n && n->next; n = n->next) {
            if (n->object && n->next->object) {
                Point3 from, to;
                from = ((GameObject *)n->object)->pos + Point3(0.0f, 0.0f, 36.0f);
                to = ((GameObject *)n->next->object)->pos + Point3(0.0f, 0.0f, 36.0f);
                if (lightning[i] == -1)
                    lightning[i] = P_StartLightning(from, to, 0x104, 4, 16.0f, 8.5f, 0xFF000FDC);
                else
                    P_MoveLightning(lightning[i], from, to, 0x80, -1);
            }
            i++;
        }
    }
    for (int i = 0; i < 6; i++) {
        Point3 out, at, v;
        out = randomPoint(this);
        out *= 1.0f / sqrtf(dot(out, out));
        out *= 12.0f;
        for (int k = 0; k < 45; k++) {
            at = pos + out;
            v = randomPoint(this) * 10.0f;
            P_AddParticle(&hateballParticle, &at, &v, 0.0f);
            if (!(eRand() & 0x1F))
                P_AddParticle(&hateballSmokeParticle, &at, &v, 0.0f);
        }
    }
    if (left <= 0)
        delete this;
}
