// The lava tractor (unit main/LavaTractor) and its base.
#ifndef LAVATRACTOR_H
#define LAVATRACTOR_H
#pragma interface       // see vehicle.h

#include "vehicle.h"

// Its constructor is inlined in the tractor's, so the position is copied once more there.
class LavaVehicle : public Vehicle {
public:
    LavaVehicle(Point3 at, short ang, char **tags) : Vehicle(at, ang, tags, 0) {}
};

class LavaTractor : public LavaVehicle {    // 0x940 bytes
public:
    int idleSound;              // 0x938
    int moveSound;              // 0x93C

    LavaTractor(Point3 at, short ang, char **tags);
    virtual void eventActivate();                                   // 0xA0
    virtual void eventDeActivate();                                 // 0xA8
    virtual void eventGasOn();                                      // 0xB0
    virtual void eventGasOff();                                     // 0xB8
    virtual void eventCurRPM();                                     // 0xC0
    virtual void eventCollisionGround();                            // 0xC8
    virtual void eventCollisionWall(Point3 *vel, Point3 *normal);   // 0xD0
    virtual void eventSteeringChange();                             // 0xD8
    virtual void set();                                             // 0xE0
};

#endif
