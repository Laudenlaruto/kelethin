// The health of a slot of player[] (playergold.h), as the record from 0xA0 on that it is in retail.
#ifndef PLAYERVITALS_H
#define PLAYERVITALS_H

#include "playergold.h"

// Not a member of PlayerGold: as a union with hp and hpv, playerInit, Player::msg_run and others stop matching.
struct PlayerVitals {
    char pad00[0x0C];
    float health;               // 0x0C: PlayerGold::hp
    float maxHealth;            // 0x10: PlayerGold::hpv.maxHp
};

// The vitals of the player in slot i of the list. startNewWorld works out the list (0x002CD490), then + 160 (0x002CD498) and + 36 (0x002CD4A8) from it.
static inline PlayerVitals *vitalsOf(PlayerGold *list, int i) { return (PlayerVitals *)list[i].pad0A0; }

#endif
