// OniBall::msg_collision (unit main/Chest), on its own.
#include "gameobject.h"
#include "playerclass.h"
#include "skill.h"
#include "playergold.h"
#include "pad.h"
#include "balance.h"

extern Skill *skills[];
extern int frameNm;
extern struct pad pad[];
extern int blockButton[];
int playerGetSkillRank(int who, int skill);

// Collided with a blocking player who has Life Tap: absorbs the ball and heals.
void OniBall::msg_collision(GameObject *o)
{
    Player *c = (Player *)o;
    if (!(c->flags & 0x20000)) {
      if (c->flags & 0x40) {
        if (playerGetSkillRank(c->slot, 0x3B) > 0) {
            if (pad[c->slot].buttons & blockButton[c->slot]) {
                c->glowFrame = frameNm;
                PlayerGold *p = &player[c->slot];
                int amt = ((SkillLifeTap *)skills[0x3B])->getAmount(playerGetSkillRank(c->slot, 0x3B));
                amt = lifeTapAmount(amt, playerGetSkillRank(c->slot, 0x3B), givesMana == 0 ? p->hpv.maxHp : p->energy.max);
                if (givesMana == 0) {
                    p->hpv.healthPool += amt;
                    if (p->hpv.maxHp < p->hp + p->hpv.healthPool)
                        p->hpv.healthPool = p->hpv.maxHp - p->hp;
                    c->timers[8] = 0x1E;
                } else if (givesMana == 1) {
                    p->energy.pool += amt;
                    if (p->energy.max < p->energy.current + p->energy.pool)
                        p->energy.pool = p->energy.max - p->energy.current;
                    c->timers[10] = 0x1E;
                }
                endFrame = frameNm;
            }
            }
        }
    }
}
