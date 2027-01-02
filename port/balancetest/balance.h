#pragma once
struct Duel { int power, won; float health, least, most, left, enemyHealth, enemyLeast, enemyMost, enemyLeft, seconds; };
void balanceHero(int level, int points);        // points: on top of the starting value, in intelligence and in stamina
void balanceVitals(float *health, float *mana);
int balanceClass();
float balanceSpell(const char *target, int skill, int rank, unsigned random, float distance);      // what it costs a target in five seconds
int balanceWeapon(int skill, int rank);
int balanceRiposte(int rank, float *damage);
float balanceRegeneration(int feat, int skill, int rank, bool mana);
int balanceDuel(const char *name, int rank, float difficulty, int game, unsigned random, Duel *d);     // 0: nobody came
