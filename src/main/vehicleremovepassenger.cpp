// Vehicle::removePassenger (unit main/Vehicle), on its own.
#include "vehicle.h"
#include "net.h"
#include "player.h"

// Takes `who` out of their seat and sets them down: the driver is put 20 units ahead of the vehicle where there is room.
void Vehicle::removePassenger(int who)
{
    int found = 0;
    for (int i = 0; i < seatCount; i++) {
        if (seatKey[i] == who) {
            seatKey[i] = -1;
            found = 1;
            seatsTaken--;
            seatLoad[i] = -1;
            ((Player *)player[who].creature)->dismount();
            Player *p = (Player *)player[who].creature;
            int isDriver = who == driver;
            p->vehicle = 0;
            if (isDriver) {
                Point3 at;
                at.x = orient.m[0] * 20.0f;
                at.y = orient.m[1] * 20.0f;
                at.z = orient.m[2] * 20.0f;
                Point3 *pp = &p->pos;
                at.x += pp->x;
                at.y += pp->y;
                at.z += pp->z;
                Point3 spot = objectFindEmptySpot(at, 0x30, 0x30, 0);
                Point3 held = spot;
                player[who].creature->pos = held;
                helpPending = 0;
            }
            break;
        }
    }
    if (found) {
        if (who == driver) {
            eventDeActivate();
            driver = -1;
        }
        boardDelay = 30.0f;
    }
}
