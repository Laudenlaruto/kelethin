// main/displayQuestInfo's givePlayerSkill, in a file of its own: its registers depend on the compiler's
// hash of the other names in the file it is compiled from (docs/decompiling.md, fragile functions).
#include "net.h"
#include "player.h"
#include "light.h"

extern "C" char *strcpy(char *, const char *);
void playerSetSkillRank(int p, int skill, int rank);
int playerGetSkillRank(int p, int skill);

// Puts the skill on the player's list of "newstyle" special attacks, in the first free slot, unless a skill of the kind that
// starts at rank 1 or a slot of that skill is already there; the skill's rank is raised to at least 1.
void givePlayerSkill(int skill, int p)
{
    PlayerGold *g = &player[p];
    if (skills[skill]->kind == 3)
        return;
    int free = -1;
    for (int i = 0; i < 15; i++) {
        if (!(g->skillSlots[i].skill == -1))
            continue;
        free = i;
        break;
    }
    for (int i = 0; i < 15; i++) {
        if (g->skillSlots[i].skill == skill)
            free = -1;
    }
    if (free == -1)
        return;
    PlayerGold::SkillSlot *s = &player[p].skillSlots[free];
    memset(s, 0, sizeof(PlayerGold::SkillSlot));
    strcpy(s->name, "newstyle");
    s->skill = skill;
    s->kind = skills[skill]->kind;
    s->active = 1;
    playerSetSkillRank(p, skill, maxInt(1, playerGetSkillRank(p, skill)));
}
