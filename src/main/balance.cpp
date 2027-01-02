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

// The player that `who` is, if the balance is improved
static const PlayerGold *improved(const void *who)
{
    const GameObject *o = (const GameObject *)who;
    return host_balance && o && (o->flags & 0x40) ? &player[((const Player *)o)->slot] : 0;
}

// A hundredth more for each point of the attribute above those that the class starts with
static float powerOf(const void *caster, int which)
{
    const PlayerGold *g = improved(caster);
    return g ? 1.0f + above(g->charClass, which, g->attr[which]) * 0.01f : 1.0f;
}
float spellPower(const void *caster) { return powerOf(caster, 1); }
float strengthPower(const void *caster) { return powerOf(caster, 0); }

// Ten of a hundred at every rank in the original
int riposteChance(int chance, int rank, const void *who) { return improved(who) && rank > 0 ? chance + rank - 1 : chance; }

// At least a hundredth of all the player can have for each rank
int lifeTapAmount(int amount, int rank, float most)
{
    const int share = (int)(most * rank * 0.01f);
    return host_balance && share > amount ? share : amount;
}
float spellReaderHealth() { const PlayerGold *g = improved(spellReader); return g ? g->hpv.maxHp : 0.0f; }

// The ranger's Regeneration gives as much as the wizard's Concentration (the feat 0x200 in Player::playerRegenerateEnergy)
int regeneration(int percent, int rank) { return host_balance && rank > 0 ? rank * 15 + 20 : percent; }

// The gas hurts twice a second for a tenth of this: here a tenth of what the arrow does, in the original always the least there is
int arrowGas(int poison, int damage, const void *caster) { return improved(caster) ? spellDamage(damage, caster) : poison; }

// The strength of a summoned skeleton is the difficulty of a level whose monsters it equals: at most 32 in the original, while the last levels have more than 60.
// Here it also grows with its master: with the highest rank to the master's level, and more by their intelligence.
int skeletonPower(const void *caster, int power, int rank)
{
    const PlayerGold *g = improved(caster);
    if (!g)
        return power;
    int grown = (int)(g->level * (rank + 10) / 30.0f * spellPower(caster));
    return rank > 0 && grown > power ? grown : power;
}
#endif
