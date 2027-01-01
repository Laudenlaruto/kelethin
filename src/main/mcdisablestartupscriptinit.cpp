// The start-up code of the unit that begins with mcDisableStartupScript: the copy of the players that saving works on, and their places.
#include "item.h"
#include "net.h"

char mcDisableStartupScript = 0;

Point3 playerChangeOldPos[4];
PlayerGold tempPlayerStruct[4];
Point3 MC_SpawnPoint[4];
Point3 originalPos[4];
