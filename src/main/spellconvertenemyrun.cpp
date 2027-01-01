// SpellConvertEnemy::run (unit main/SkillConvertEnemy), on its own: the constructor's file declares the creatures by hand.
#include "skillbase.h"
#include "spells.h"
#include "gameobject.h"
#include "creature.h"
#include "particle.h"
#include "vec.h"

void *blockAlloc(int size);
float icos(int a);
float isin(int a);
void matMakeTransYaw(Matrix34 *m, Point3 at, short yaw);
void P_SetParticleSystemMatrix(int id, Matrix34 *m);
void P_OpenParticleSystem(int id);
void P_CloseParticleSystem(int id);
unsigned short *textGetString(char *name);
extern ParticleDef convertP asm("convertP_008D6B90");    // static in the unit

// To the nearest int.
#define ROUND(x) ((x) >= 0.0f ? (int)((x) + 0.5f) : (x) < 0.0f ? (int)((x) - 0.5f) : 0)

// Four seconds long particles turn around the victims, then each of them is charmed or not; big ones resist better, and undead are immune.
void SpellConvertEnemy::run(Point3 p, short heading)
{
    int decide;
    int chance = 0;
    Point3 at, vel, dir;
    float frames = skill->evaluateRampAtRank(1, rank) * 60;
    time += 0.12189825f;
    angle += 0x172D;
    dir.x = icos((short)angle);
    dir.y = isin((short)angle);
    dir.z = 0.0f;
    dir *= 0.5f;
    decide = time > 4.0f;
    if (decide)
        chance = skill->evaluateRampAtRank(2, rank);
    int i = 0;
    for (ListNode *n = victims.first; n; n = n->next) {
        Creature *c = (Creature *)n->object;
        if (!c)
            continue;
        if (decide) {
            if (*(char *)&c->species == 0x10) {
                new (blockAlloc(sizeof(FlyingText))) FlyingText(c->pos, 0, 0, 0, 0, 0, textGetString("immune"));
                continue;
            }
            int odds, big;
            if (c->radius > 20.0f) {
                big = 1;
                odds = ROUND(chance * 0.5f);
            } else {
                big = 0;
                odds = chance;
            }
            if ((int)((unsigned)syncRand() % 100 + 1) < odds) {
                c->flash.charmTime = frames * 0.016666666f;       // the charm in seconds
                c->flags64 |= 0x400000;
                c->charm((int)frames);
            } else if (big) {
                new (blockAlloc(sizeof(FlyingText))) FlyingText(c->pos, 0, 0, 0, 0, 0, textGetString("resist"));
            }
        } else {
            Matrix34 m;
            matMakeTransYaw(&m, c->pos, c->heading);
            P_SetParticleSystemMatrix(particles[i], &m);
            at = dir * c->radius;
            at.z = time * c->radius;
            vel = dir * 6.8499995f;
            P_OpenParticleSystem(particles[i]);
            P_AddParticle(&convertP, &at, &vel, 0.0f);
            P_CloseParticleSystem(particles[i]);
        }
        i++;
    }
    if (decide)
        delete this;
}
