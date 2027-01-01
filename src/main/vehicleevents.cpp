// Vehicle's empty default event hooks (main/GameObject_3), with a local stand-in class so the headers are left alone.
#include "vehicle.h"

void Vehicle::eventActivate() {}
void Vehicle::eventDeActivate() {}
void Vehicle::eventGasOn() {}
void Vehicle::eventGasOff() {}
void Vehicle::eventCurRPM() {}
void Vehicle::eventCollisionGround() {}
void Vehicle::eventCollisionWall(Point3 *a, Point3 *b) {}
void Vehicle::eventSteeringChange() {}
int Vehicle::doMyUniqueForces() { return 0; }
