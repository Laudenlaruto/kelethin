// The two boats (unit main/Boat). They look like one class with two names: only the hull's thrust differs.
#ifndef BOAT_H
#define BOAT_H
#pragma interface       // see vehicle.h

#include "vehicle.h"

class Boat : public Vehicle {       // 0x938 bytes
public:
    Boat(Point3 at, short heading, char **tags);
    virtual void set();                 // 0xE0
    virtual int doMyUniqueForces();     // 0xE8
};

class SkulBoat : public Vehicle {   // 0x938 bytes
public:
    SkulBoat(Point3 at, short heading, char **tags);
    virtual void set();                 // 0xE0
    virtual int doMyUniqueForces();     // 0xE8
};

#endif
