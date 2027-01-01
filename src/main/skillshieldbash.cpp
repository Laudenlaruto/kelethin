// SkillShieldBash (main/SkillShieldBash).
#include "skill.h"
#include "player.h"
#include "net.h"


unsigned short *textGetString(char *name);

// Like the bash: a player needs something in hand, else the warning shows.
int SkillShieldBash::canCast(Creature *c)
{
    int ok = 1;
    if (c->flags & 0x40) {
        if (!player[((Player *)c)->slot].equipped[3]) {
            hudSetInfoMessage(textGetString("shieldbash_warn"), 0xB4, ((Player *)c)->slot, 0);
            ok = 0;
        }
    }
    return ok;
}
