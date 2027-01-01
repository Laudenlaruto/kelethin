// VIWndSplash: the network configuration that is chosen.
#include "viwndsplash.h"

ezNetCnfCombination VIWndSplash::NetCnfCombination()
{
    return configurations[connect.selection].combination;
}
