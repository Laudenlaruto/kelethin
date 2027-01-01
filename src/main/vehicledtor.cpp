// Vehicle::~Vehicle (unit main/Vehicle), on its own.
#include "vehicle.h"

// Closes the gap it leaves in vehicleList, renumbering the vehicles after it.
Vehicle::~Vehicle()
{
    for (int i = index; i < vehicleCount - 1; i++) {
        vehicleList[i] = vehicleList[i + 1];
        vehicleList[i]->index--;
    }
    vehicleCount--;
}
