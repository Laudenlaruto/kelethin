// The start-up code of the unit that begins with objectIgnoreFlags: the lists of the objects.
#include "objectlists.h"

int objectIgnoreFlags = 0;

Point3 objectVisPoints[4];
ListHead runList;
ListHead mediumRunList[15];
ListHead slowRunList[60];
ListHead deleteList;
ListHead alwaysDrawList;
ListHead objectGrid[120][120];
ListHead ghostObjectGrid[120][120];
extern ListHead offTheGrid asm("offTheGrid_00486890");
ListHead offTheGrid;
