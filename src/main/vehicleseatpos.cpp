// Vehicle::getSeatPosition (unit main/Vehicle), on its own.
#include "vehicle.h"

// Where a seat is in the world: its offset turned by the vehicle's orientation, plus the rider's own offset turned by the
// rider's angles on top of it.
static inline void addTo(Point3 *a, Point3 *b)
{
    a->x += b->x;
    a->y += b->y;
    a->z += b->z;
}

void Vehicle::getSeatPosition(int seat, Point3 *out)
{
    Point3 p;
    if (riders[seat]) {
        Point3 body;
        Matrix33 m = orient;
        matTransform(&body, &m, &seatOffset[seat]);
        matRot(&m, 2, (short)(int)(riders[seat]->yaw * 0.0055555553f * 32767.0f));
        matRot(&m, 0, (short)(int)(riders[seat]->pitch * 0.0055555553f * 32767.0f));
        matTransform(&p, &m, &riders[seat]->offset);
        addTo(&p, &body);
    } else {
        matTransform(&p, &orient, &seatOffset[seat]);
    }
    Point3 *at = &pos;
    out->x = at->x + p.x;
    out->y = at->y + p.y;
    out->z = at->z + p.z;
}
