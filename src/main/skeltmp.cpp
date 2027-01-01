// Unit main/Skeleton.
#include "monsters.h"


void Skeleton::msg_alert(int kind, float radius, Point3 where, GameObject *who)
{
    if (kind == 2 && f460 != 0) {
        if (state == 3 || state == 5) {
            if (who) {
                int r = iatan2(who->pos.y - pos.y, who->pos.x - pos.x);
                if ((unsigned)(r - heading + 0x270F) < 0x4E1F)
                    setState(15);
            }
        }
    }
}
