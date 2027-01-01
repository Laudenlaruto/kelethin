// Vehicle::getClosestSeat (unit main/Vehicle), on its own.
#include "vehicle.h"

// The free passenger seat (never the driver's) nearest to `from` on the ground plane, or -1 when none is free.
int Vehicle::getClosestSeat(Point3 *from)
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
