// SkillCyclone::canCast (main/SkillCyclone).
#include "net.h"
#include "skill.h"
#include "player.h"


unsigned short *textGetString(char *name);
void hudSetInfoMessage(unsigned short *text, int time, int a, char b);


// A player can cast it only when that state is not 4; else the warning shows.
int SkillCyclone::canCast(Creature *c)
{
    int ok = 1;
    if (c->flags & 0x40) {
        if (player[((Player *)c)->slot].animSet == 4) {
            ok = 0;
            hudSetInfoMessage(textGetString("cyclone_warn"), 0xB4, ((Player *)c)->slot, 0);
        }
    }
    return ok;
}
