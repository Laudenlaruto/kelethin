// initMiniboss / getMinibossName of the monsters that have a numbered miniboss variant.
#include "monsters.h"

extern "C" int sprintf(char *, const char *, ...);


extern char cyclopsName[] asm("buffer.1056_007D70B0");
extern char wraithName[] asm("buffer.1059");
extern char maleDarkElfName[] asm("buffer.1090");
extern char orcName[] asm("buffer.1093");
extern char goblinName[] asm("buffer.1100");
extern char mummyName[] asm("buffer.1071");

void SeaMonster::initMiniboss() { miniboss = eRand() % 18 + 1; }
void Cyclops::initMiniboss() { miniboss = eRand() % 9 + 1; }
void Wraith::initMiniboss() { miniboss = eRand() % 20 + 1; }
void Orc::initMiniboss() { miniboss = eRand() % 18 + 1; }
void Goblin::initMiniboss() { miniboss = eRand() % 15 + 1; }
void Mummy::initMiniboss() { miniboss = eRand() % 18 + 1; }

const char *Cyclops::getMinibossName()
{
    sprintf(cyclopsName, "MBCyclops%d", miniboss);
    return cyclopsName;
}

const char *Wraith::getMinibossName()
{
    sprintf(wraithName, "MBWraith%d", miniboss);
    return wraithName;
}

const char *MaleDarkElf::getMinibossName()
{
    sprintf(maleDarkElfName, "MBDarkElf%d", miniboss);
    return maleDarkElfName;
}

const char *Orc::getMinibossName()
{
    sprintf(orcName, "MBOrc%d", miniboss);
    return orcName;
}

const char *Goblin::getMinibossName()
{
    sprintf(goblinName, "MBGoblin%d", miniboss);
    return goblinName;
}

const char *Mummy::getMinibossName()
{
    sprintf(mummyName, "MBMummy%d", miniboss);
    return mummyName;
}
