// The port's own balance: a choice of the player (the setting "Balance"). Without it, and on the PS2, everything is as in the original.
#pragma once

#ifdef FAYDARK_PC
extern int host_balance;                        // port/platform/host.cpp: the player's choice
extern const void *spellReader;                 // the player whose skills are on the screen: the texts tell what the spells do in their hands
float spellPower(const void *caster);           // times the damage of the spells of this object
int skeletonPower(const void *caster, int power, int rank);
float attributeReward(int charClass, int which, int value);
inline int spellDamage(int damage, const void *caster) { return host_balance ? (int)(damage * spellPower(caster) + 0.5f) : damage; }
inline float spellDamage(float damage, const void *caster) { return host_balance ? damage * spellPower(caster) : damage; }
#else
#define spellReader 0
inline int spellDamage(int damage, const void *) { return damage; }
inline float spellDamage(float damage, const void *) { return damage; }
#endif
