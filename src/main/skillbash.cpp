// SkillBash (main/SkillBash).
#include "skill.h"
#include "player.h"
#include "net.h"


unsigned short *textGetString(char *name);

// A player can bash only with something to bash with; else the warning shows.
int SkillBash::canCast(Creature *c)
{
    int ok = 1;
    if (c->flags & 0x40) {
        if (!player[((Player *)c)->slot].equipped[3]) {
            hudSetInfoMessage(textGetString("bash_warn"), 0xB4, ((Player *)c)->slot, 0);
            ok = 0;
        }
    }
    return ok;
}
