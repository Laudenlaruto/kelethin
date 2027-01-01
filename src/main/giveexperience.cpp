// main/displayQuestInfo's givePlayerExperience, in a file of its own like givePlayerSkill: with it in displayquestinfo.cpp the address of
// a skill slot in givePlayerFeat is made another way (docs/decompiling.md, fragile functions).
#include "net.h"
#include "player.h"
#include "resource.h"

extern int experienceTable[];           // the experience each level starts at
unsigned short *textGetString(char *name);
void hudSetInfoMessage(unsigned short *text, int time, int player, char always);

// Gives player `p` experience; for every level it brings, the player gets skill points (1 up to level 5, then 2, 3, 4 and 5
// from levels 6, 16, 26 and 36) and 3 ability points, the health and energy are restored, and the level-up sound and message
// play.
void givePlayerExperience(int p, int xp)
{
    PlayerGold *g = &player[p];
    g->experience += xp;
    for (;;) {
        if (g->experience < experienceTable[g->level])
            break;
        int level = g->level;
        if (level < 6)
            g->skillPoints += 1;
        else if (level < 16)
            g->skillPoints += 2;
        else if (level < 26)
            g->skillPoints += 3;
        else if (level < 36)
            g->skillPoints += 4;
        else
            g->skillPoints += 5;
        g->level++;
        g->abilityPoints += 3;
        playerRecomputeAbilityModifiers();
        if (g->hp > 0.0f) {
            g->hp = g->hpv.maxHp;
            g->energy.current = g->energy.max;
        }
        if (netPlayerIsLocal(p))
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_lvlup.anm"), 0, 1.0f);
        hudSetInfoMessage(textGetString("LevelUpMessage"), 180, p, 0);
    }
}
