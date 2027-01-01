// Vehicle::addPassenger (unit main/Vehicle), on its own.
#include "vehicle.h"
#include "net.h"
#include "player.h"

extern "C" void *memset(void *, int, __SIZE_TYPE__);
extern int frameNm;

inline int Vehicle::getClosestSeat(Point3 *from)
{
    int best = -1;
    float bestDist = 100000.0f;
    for (int i = 1; i < seatCount; i++) {
        if (seatKey[i] == -1) {
            Point3 p;
            getSeatPosition(i, &p);
            float dx = p.x - from->x;
            float dy = p.y - from->y;
            float d = sqrtf(dx * dx + dy * dy);
            if (d < bestDist) {
                bestDist = d;
                best = i;
            }
        }
    }
    return best;
}

// Seats `who` (-1 empties every seat): at the wheel if it is free, otherwise in the free seat nearest to them.
void Vehicle::addPassenger(int who)
{
    if (who == -1) {
        seatsTaken = 0;
        int none = -1;
        for (int i = 3; i >= 0; i--)
            seatKey[i] = none;
        memset(boardedFrame, 0, sizeof(boardedFrame));
        return;
    }
    int seat;
    if (driver == -1 && locked == 0)
        seat = 0;
    else
        seat = getClosestSeat(&player[who].creature->pos);
    seatKey[seat] = who;
    seatsTaken++;
    seatLoad[seat] = 1;
    if (driver == -1 && locked == 0) {
        helpPending = 1;
        driver = who;
        eventActivate();
    }
    boardedFrame[who] = frameNm;
    Player *p = (Player *)player[who].creature;
    p->vehicle = this;
    p->action = PLAYER_SITTING;
}
