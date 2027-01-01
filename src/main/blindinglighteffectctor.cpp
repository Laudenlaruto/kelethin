// BlindingLightEffect::BlindingLightEffect (unit main/SkillBlindingLight), on its own.
#include "skillobjects.h"
#include "spells.h"
#include "creature.h"
#include "list.h"

extern int frameNm;

// Blinds the enemies in the radius by chance, then spawns the light and the shaft.
BlindingLightEffect::BlindingLightEffect(Point3 at, int rank, Creature *caster, Skill *skill) : GameObject(at, 0, 0)
{
    GameObject *list[64];
    flags |= 0x421B;
    endFrame = frameNm + 60;
    reach = skill->evaluateRampAtRank(3, rank) * 12;
    float r = reach;
    Point3 lo(pos.x - r, pos.y - r, pos.z - r);
    Point3 hi(pos.x + r, pos.y + r, pos.z + r);
    objectFindInBox(lo, hi, list, 64);
    int i = 0;
    while (list[i]) {
        Creature *c = (Creature *)list[i];
        i++;
        if (caster->isEnemy(c)) {
            int chance = skill->evaluateRampAtRank(0, rank);
            if (isBoss(c))
                chance = chance / 2 + 1;
            if ((float)(int)eRand() * 0.0000152587890625f * 100.0f < (float)chance) {
                SpellBlindingLight *s = (SpellBlindingLight *)blockAlloc(sizeof(SpellBlindingLight));
                if (s)
                    new (s) SpellBlindingLight(rank, caster, c, skill);
                c->addSpell(s);
                c->confuse(skill->evaluateRampAtRank(2, rank) * 60);
            }
        }
    }
    void *mem = blockAlloc(sizeof(LightEffect));
    if (mem)
        new (mem) LightEffect(pos, 86.0f, 128.0f, 250.0f, -32.0f, 0, 0, 0, 0, (float)(reach + 0x18),
                              (float)(reach / 2 + 0x18), 0.5999999762f, 1.0f);
    void *mem2 = blockAlloc(sizeof(GlowingShaft));
    if (mem2)
        new (mem2) GlowingShaft(pos, 60, 86, 128, 250);
    objectAddToRunList(this);
}

// The particles of the unit.
#include "particle.h"
ParticleDef blindinglightParticle1(250, 200, 100, 255, 0, 0, 0, 0, 40.0f, 10.0f, -5.0f, 1, 1, 9, 0);
ParticleDef blindinglightParticle2(255, 200, 170, 128, 250, 225, 135, 0, 38.0f, 20.0f, 1.4f, 1, 2, 15, 0);
ParticleDef blindinglightParticle3(86, 126, 250, 134, 4, 63, 105, 0, 20.0f, 0.0f, 1.4f, 2, 2, 15, 0);
