// The port's own balance (balance.h). Nothing here is from the original.
#include "gameobject.h"
#include "playergold.h"
#include "player.h"
#include "balance.h"

#ifdef FAYDARK_PC
extern int abilityTable[5][4];                  // per class: the starting attributes

const void *spellReader = 0;

// What a point of stamina gives in health and a point of intelligence in mana, as in Champions: Return to Arms. That game gives less for a level in return; here
// the level gives what it always did, and only the points above those that the class starts with count this much.
static const float healthEach[5] = {2.4f, 2.0f, 2.1f, 2.0f, 1.6f}, manaEach[5] = {1.5f, 2.2f, 2.2f, 1.7f, 2.4f};

static int above(int charClass, int which, int value)
{
    int more = value - abilityTable[charClass][which];
    return more > 0 ? more : 0;
}

// What comes on top of the original's half a point each. which: 1 intelligence, 3 stamina
float attributeReward(int charClass, int which, int value)
{
    if (!host_balance)
        return 0.0f;
    return (float)(int)(above(charClass, which, value) * ((which == 1 ? manaEach : healthEach)[charClass] - 0.5f));
}

// A hundredth more for each point of intelligence above those that the class starts with
float spellPower(const void *caster)
{
    const GameObject *o = (const GameObject *)caster;
    if (!host_balance || !o || !(o->flags & 0x40))
        return 1.0f;
    const PlayerGold *g = &player[((const Player *)o)->slot];
    return 1.0f + above(g->charClass, 1, g->attr[1]) * 0.01f;
}

// The strength of a summoned skeleton is the difficulty of a level whose monsters it equals: at most 32 in the original, while the last levels have more than 60.
// Here it also grows with its master: with the highest rank to the master's level, and more by their intelligence.
int skeletonPower(const void *caster, int power, int rank)
{
    const GameObject *o = (const GameObject *)caster;
    if (!host_balance || !o || !(o->flags & 0x40))
        return power;
    int grown = (int)(player[((const Player *)o)->slot].level * (rank + 10) / 30.0f * spellPower(caster));
    return rank > 0 && grown > power ? grown : power;
}
#endif
