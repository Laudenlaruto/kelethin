// The start-up code of the unit that begins with hudNoDraw: what the head-up display loads.
#include "vec.h"
#include "hud.h"
#include "resource.h"

char hudNoDraw = 0;

Point3 drawCompassPoint;
GoldNumber goldNumber[8];
ResourceMap hudBox("hud.lmp", "hudbox.tex");
ResourceMap spellBook("hud.lmp", "spellbook.tex");
ResourceMap emptySpell("icons.lmp", "icblank.tex");
