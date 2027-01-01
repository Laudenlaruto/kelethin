// amxPlanarSteel (main/amxGivePlayerItem), apart from the headers.
#include "net.h"
#include "player.h"
#include "spells.h"

struct __amx;
extern int nmPlayers;

// Gives every player's creature the Planar Steel effect, and fills up the hit points of those who live.
int amxPlanarSteel(__amx *amx, int *params)
{
    int i;

    for (i = 0; i < nmPlayers; i++) {
        if (player[i].hp > 0.0f)
            player[i].hp = player[i].hpv.maxHp;
        if (player[i].creature) {
            Spell *s = new (blockAlloc(sizeof(SpellPlanarSteelEffect))) SpellPlanarSteelEffect(1, player[i].creature, skills[0x1D]);
            player[i].creature->addSpell(s);
        }
    }
    return 0;
}
