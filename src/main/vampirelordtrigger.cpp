// VampireLord::msg_trigger (main/VampireLord), on its own.
#include "monsters.h"
#include "animationstate.h"
#include "list.h"
#include "vec.h"

extern int bossMeterCurrent;            // the boss's health, as the boss meter shows it
extern char bossMeterName[];            // the text key of the boss's name
extern "C" char *strcpy(char *dst, const char *src);
extern int bossMeterMax;
extern char *batParams[2];
void soundResetStream(int stream);
void soundStartMusic(char *name, int flags);

// Trigger 1 puts it on the boss meter and starts its music; trigger 0 either turns it into state 0x16 and throws six bats
// around it (when the processing flag 8 is set) or schedules the next two timers.
void VampireLord::msg_trigger(int id)
{
    if (id == 1) {
        strcpy(bossMeterName, "VampireLord");
        bossMeterCurrent = (int)hitPoints;
        bossMeterMax = (int)maxHitPoints;
        soundResetStream(0);
        soundStartMusic("mx_boss_act2_vamplord_l.vag", 0x103);
    } else if (id == 0) {
        if (processing & 8) {
            state = 0x16;
            f400 = stunStart;
            f3C8 = 0;
            for (int i = 0; i < 6; i++) {
                unsigned short a = heading + i * 0x1555 - 0x3FFF;
                a = a + (int)(eRand() % 12000) - 6000;
                Point3 at;
                at.x = icos(a) * 240.0f;
                at.y = isin(a) * 240.0f;
                at.z = height * 0.5f;
                at += pos;
                Critter *c = new (blockAlloc(sizeof(Critter))) Critter("bat", at, (short)(a + 0x801F), batParams);
                if (c)
                    listOnewayLink(&f404, LINKS(c), c);
            }
            animAddTransitionTo(&animation, (AnimationHeader *)resources[18].anim, 0.1f, 3);
        } else {
            f3FC = 1;
            f3F8 = stunStart + 0x78;
        }
    }
}
