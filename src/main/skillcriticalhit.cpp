// SkillCriticalHit::getCriticalChance (unit main/SkillCriticalHit). Like skillcancast.cpp it includes creature.h, which
// owns Spell, so the skill and the spell are declared here by what is used (the vptr sits at 0x60, see skill.h).
#include "skill.h"
#include "spells.h"
#include "net.h"
#include "item.h"
#include "player.h"

extern int nmPlayersAlive;
extern int playersAlive[];              // the numbers of the players that are alive
int playerGetSkillRank(int who, int skill);

// The chance of a critical hit for p: the skill rank of p, or of the nearest other player in range who has the spell
// running and a rank of its own (the aura helps its neighbours).
float SkillCriticalHit::getCriticalChance(Player *p, int level)
{
    if (level == 0 || !p->checkIfSpellIsRunning(typeid(SpellCriticalHit))) {
        level = 0;
        for (int i = 0; i < nmPlayersAlive; i++) {
            int n = playersAlive[i];
            if (n == p->slot)
                continue;
            Point3 *mine = &p->pos;
            Point3 *at = &player[n].creature->pos;
            float dx = at->x - mine->x;
            float dy = at->y - mine->y;
            float dz = at->z - mine->z;
            if (dx * dx + dy * dy + dz * dz < 1000000.0f) {
                if (player[playersAlive[i]].creature->checkIfSpellIsRunning(typeid(SpellCriticalHit))) {
                    int rank = playerGetSkillRank(playersAlive[i], 0x35);
                    if (rank) {
                        float reach = (float)(evaluateRampAtRank(1, rank) * 12);
                        Point3 *o = &player[playersAlive[i]].creature->pos;
                        float ex = o->x - mine->x;
                        float ey = o->y - mine->y;
                        float ez = o->z - mine->z;
                        if (ex * ex + ey * ey + ez * ez < reach * reach) {
                            if (rank > 0)
                                level = rank;
                            break;
                        }
                    }
                }
            }
        }
    }
    int rank = tweekRank(level, 20);
    if (rank == 0)
        return 0.0f;
    return (float)evaluateRampAtRank(0, rank) * 0.01f;
}

// The particles of the unit.
#include "particle.h"
extern ParticleDef aura asm("aura_008D76D0");
ParticleDef aura(107, 210, 209, 140, 198, 199, 244, 147, 2.0f, 1.0f, -2.0f, 2, 1, 5, 0);
