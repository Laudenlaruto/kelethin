// SkulBoat::SkulBoat (unit main/Boat), on its own.
#pragma implementation "boat.h"       // the destructor and type info of the boats come out here
#include "boat.h"

extern _worldHeader *world;

// Puts the boat on the water at its start.
// A vehicle that remembers where it was put and resets afloat.
SkulBoat::SkulBoat(Point3 at, short heading, char **tags) : Vehicle(at, heading, tags, 1)
{
    worldCheckForWater(world, pos, 32.0f, &pos.z);
    startPos = pos;
    flags &= 0xFFEFFFFF;
    Reset(0);
}
