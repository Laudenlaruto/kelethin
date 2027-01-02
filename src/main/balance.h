// The port's own balance: a choice of the player (the setting "Balance"). Without it, and on the PS2, everything is as in the original.
#pragma once

#ifdef FAYDARK_PC
extern int host_balance;                        // port/platform/host.cpp: the player's choice
extern const void *spellReader;                 // the player whose skills are on the screen: the texts tell what the spells do in their hands
float spellPower(const void *caster);           // times the damage of the spells of this object
float strengthPower(const void *caster);        // and of what needs strength
int riposteChance(int chance, int rank, const void *who);
int lifeTapAmount(int amount, int rank, float most);      // most: the player's maximum of it
int arrowGas(int poison, int damage, const void *caster);
int regeneration(int percent, int rank);
float spellReaderHealth();
int skeletonPower(const void *caster, int power, int rank);
float attributeReward(int charClass, int which, int value);
inline int spellDamage(int damage, const void *caster) { return host_balance ? (int)(damage * spellPower(caster) + 0.5f) : damage; }
inline float spellDamage(float damage, const void *caster) { return host_balance ? damage * spellPower(caster) : damage; }
inline int strengthDamage(int damage, const void *caster) { return host_balance ? (int)(damage * strengthPower(caster) + 0.5f) : damage; }
#else
#define spellReader 0
inline int spellDamage(int damage, const void *) { return damage; }
inline float spellDamage(float damage, const void *) { return damage; }
inline int strengthDamage(int damage, const void *) { return damage; }
inline int riposteChance(int chance, int, const void *) { return chance; }
inline int lifeTapAmount(int amount, int, float) { return amount; }
inline int arrowGas(int poison, int, const void *) { return poison; }
inline int regeneration(int percent, int) { return percent; }
#endif
