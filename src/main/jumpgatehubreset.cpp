// jumpGateHubReset (unit of jumpgate.cpp), on its own: the shared headers change the order of its address loads.
#include "jumpgate.h"
extern JumpGateEntry jumpGateEntries[];
extern signed char jumpGateDestCount;
extern char MC_SavingOrLoading;
extern char *hubNames[];
char *strcpy(char *dst, const char *src);

// Resets the destinations to the hub `hub`, unless a save is going on.
void jumpGateHubReset(int hub)
{
    if (MC_SavingOrLoading == 0) {
        jumpGateDestCount = 1;
        strcpy(jumpGateEntries[0].name, hubNames[hub]);
    }
}
