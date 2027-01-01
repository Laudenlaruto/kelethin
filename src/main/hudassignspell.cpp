// hudAssignSpellBookSpell (main/hudMsgCallback), on its own with the few declarations it needs: in hudmsgcallback.cpp its
// code changed with new names in creature.h, light.h and other shared headers, which kept members out of them.

struct AnimationHeader;
class GameObject;

#include "net.h"
extern PlayerGold player[];

#include "skillbase.h"
extern Skill *skills[];

extern "C" char *strstr(const char *, const char *);
extern "C" char *strcpy(char *, const char *);
void givePlayerFeat(long long feat, int p, int slot);
int playerGetSkillRank(int p, int skill);
int netPlayerIsLocal(int player);
void *lumpFindResource(char *lump, char *name);
int soundPlaySequence(AnimationHeader *h, GameObject *at, float volume);

// Puts `spell` into slot `slot` of the spell book of player `p`: a skill (`kind` 1) or a feat. The spell already sitting in
// another slot of the first eight moves to the slot being left (given again as skill or feat). The slot's skill is read as
// `unsigned short` (retail's lhu + sll/sra test), and `old` is declared before `other`: that order gives retail's allocation
// (rasolve had said it was allocation only).
void hudAssignSpellBookSpell(int p, int slot, int kind, long spell)
{
    PlayerGold::SkillSlot *dst = &player[p].skillSlots[slot];
    int found = -1;
    for (int i = 0; i < 8; i++) {
        if (kind == 1) {
            if (player[p].skillSlots[i].skill == spell)
                found = i;
        } else {
            if (player[p].skillSlots[i].feat == spell)
                found = i;
        }
    }
    if (found != -1) {
        unsigned short old = dst->skill;
        PlayerGold::SkillSlot *other = &player[p].skillSlots[found];
        other->feat = -1;
        other->skill = old;
        if ((short)old != -1) {
            if (strstr(dst->name, "newstyle")) {
                strcpy(other->name, "newstyle");
                other->kind = skills[dst->skill]->kind;
                other->active = playerGetSkillRank(p, dst->skill);
            } else
                givePlayerFeat(0x20000, p, found);
        }
    }
    if (kind == 1) {
        strcpy(dst->name, "newstyle");
        for (int i = 0; i < 8; i++) {
            if (player[p].skillSlots[i].skill == spell)
                player[p].skillSlots[i].skill = 0;
        }
        dst->skill = spell;
        dst->kind = skills[(int)spell]->kind;
        dst->active = playerGetSkillRank(p, spell);
    } else
        givePlayerFeat(spell, p, slot);
    if (netPlayerIsLocal(p))
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_spell_assign.anm"), 0, 1.0f);
}
