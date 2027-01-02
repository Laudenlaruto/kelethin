// ShockProjectile::msg_run (main/ShockProjectile), on its own.
#include "skillbase.h"
#include "gameobject.h"
#include "creature.h"
#include "attribute.h"
#include "innoruuk.h"
#include "insphere.h"
#include "light.h"
#include "list.h"
#include "vec.h"
#include "balance.h"

void soundChangeSequenceVolume(int id, float volume);
int P_StartLightning(Point3 from, Point3 to, int width, int depth, float amp, float jitter, unsigned int color);
void P_MoveLightning(int id, Point3 from, Point3 to, int alpha, int width);
extern char D_00486108[];       // "fx.lmp"
extern char D_00477880[];       // the sound when it hits the ground
extern ParticleDef ballParticle asm("ballParticle_008D6320");              // static in the unit
extern ParticleDef ballSmokeParticle asm("ballSmokeParticle_008D6370");    // static in the unit

inline float syncRandf() { return syncRand() * 0.0000152587890625f; }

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

// The volume that is worked out first is not used. Retail shows that it was there: only with the test in front of the call does GCC keep
// the load of the sound id apart and convert `left` before it (the same in HateProjectile::msg_run).
// Flies on until it hits the ground or comes near an enemy of its caster (without one, near any creature). From there the shock jumps
// from creature to creature, everybody in the chain is hurt, and lightning joins them while the ball fades.
void ShockProjectile::msg_run()
{
    Point3 lo, hi;
    GameObject *hit = 0;
    int left = endFrame - frameNm + 300;
    float timeLeft = left;
    float volume = timeLeft / 30.0f;          // not used; the 30 is a guess
    if (volume > 1.0f)
        volume = 1.0f;
    soundChangeSequenceVolume(*(int *)pad5C, 1.0f);
    pos.x += dir.x;
    pos.y += dir.y;
    objectUpdateInGrid(this);
    if (depth0 == 0) {
        if (range != 0.0f && worldFindHeight(world, pos, 6.0f) > pos.z) {
            depth0 = 2;
            range = 0.0f;
            dir.x = 0.0f;
            dir.y = 0.0f;
            endFrame = frameNm - 270;
            soundPlaySequence((AnimationHeader *)lumpFindResource(D_00486108, D_00477880), this, 1.0f);
        } else if ((frameNm & 7) == 0) {
            GameObject *found[512];
            setPoint(&lo, pos.x - 18.0f, pos.y - 18.0f, pos.z - 18.0f);
            setPoint(&hi, pos.x + 18.0f, pos.y + 18.0f, pos.z + 18.0f);
            objectFindInBox(lo, hi, found, 512);
            for (int i = 0; found[i]; i++) {
                if (list194.first) {
                    if (!((Creature *)list194.first->object)->isEnemy(found[i]))
                        continue;
                } else {
                    if (!(found[i]->flags & 0x20))
                        continue;
                    if (found[i]->flags & 0xD)
                        continue;
                    if (found[i] == this)
                        continue;
                }
                if (dist2D(&pos, &found[i]->pos) < found[i]->radius + 18.0f) {
                    hit = found[i];
                    break;
                }
            }
            if (hit) {
                Point3 at = hit->pos;
                setPoint(&hi, at.x + 1200.0f, at.y + 1200.0f, at.z + 1200.0f);
                setPoint(&lo, at.x - 1200.0f, at.y - 1200.0f, at.z - 1200.0f);
                objectFindInBox(lo, hi, found, 512);
                for (int i = 0; found[i]; i++) {
                    if (list194.first) {
                        if (!((Creature *)list194.first->object)->isEnemy(found[i]))
                            continue;
                    } else {
                        if (!(found[i]->flags & 0x20))
                            continue;
                        if (found[i]->flags & 0xD)
                            continue;
                        if (found[i] == this || found[i] == hit)
                            continue;
                    }
                    listOnewayLink(&list50, LINKS(found[i]), found[i]);
                }
                listOnewayLink(&list50, LINKS(hit), hit);
                rangeSq = 44521.0f;
                depth = 0;
                buildShockChainList(&hit->pos);
                item::description d;
                int damage = spellDamage(skill->evaluateRampAtRank(0, rank, &list194), list194.first ? list194.first->object : 0);
                int most = damage + (int)(damage * 0.2f * syncRandf());
                setAttribute(&d, 0x18, damage, most, 0);
                for (ListNode *n = list54.first; n; n = n->next) {
                    if (n->object)
                        gameAttackResolver((GameObject *)n->object, 0, 0.0f, 0.0f, 100000, 0, 0, 0x40, &d, false);
                }
                depth0 = 1;
                range = 0.0f;
                dir.x = 0.0f;
                dir.y = 0.0f;
                endFrame = frameNm - 270;
                for (int i = 0; i < depth; i++)
                    lightning[i] = -1;
            }
        }
        int fade = 0;
        if (timeLeft <= 30.0f)
            fade = 180 - left * 6;
        *(Point3 *)&light.x = pos;
        lightSetRadius(&light, (int)(isin(frameNm * 6000) * 10.0f) - fade + 96);
        lightUpdatePosition(&light);
    }
    if (depth0 == 1) {
        int i = 0;
        for (ListNode *n = list54.first; n && n->next; n = n->next) {
            if (n->object && n->next->object) {
                Point3 from, to;
                from = ((GameObject *)n->object)->pos + Point3(0.0f, 0.0f, 36.0f);
                to = ((GameObject *)n->next->object)->pos + Point3(0.0f, 0.0f, 36.0f);
                if (lightning[i] == -1)
                    lightning[i] = P_StartLightning(from, to, 0x104, 4, 16.0f, 8.5f, 0x5E808080);
                else
                    P_MoveLightning(lightning[i], from, to, 0x80, -1);
            }
            i++;
        }
    }
    for (int i = 0; i < 42; i++) {
        Point3 out, at, v;
        out = randomPoint(this);
        out *= 1.0f / sqrtf(dot(out, out));
        out *= 17.0f;
        for (int k = 0; k < 1; k++) {
            at = pos + out;
            v = randomPoint(this) * 1.0f;
            P_AddParticle(&ballParticle, &at, &v, 0.0f);
            if (!(eRand() & 0x1F))
                P_AddParticle(&ballSmokeParticle, &at, &v, 0.0f);
        }
    }
    if (left <= 0)
        delete this;
}
