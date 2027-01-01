// Vehicle::refreshSettings (unit main/Vehicle), on its own.
#include "vehicle.h"

// Reloads the mass and the box inertia (and their inverses) from the vehicle's base settings.
void Vehicle::refreshSettings()
{
    set();
    float x = sizeX * 0.025641025f;
    float y = sizeY * 0.025641025f;
    float z = sizeZ * 0.025641025f;
    mass = baseMass;
    float x2 = x * x;
    float y2 = y * y;
    float z2 = z * z;
    float zy = z2 + y2;
    invMass = 1.0f / baseMass;
    float b = baseMass * (x2 + y2) * 0.08333333f;
    float c = baseMass * (x2 + z2) * 0.08333333f;
    float a = baseMass * zy * 0.08333333f;
    inertia.y = b;
    inertia.z = c;
    float invA = 1.0f / a;
    inertia.x = a;
    invInertia.y = 1.0f / b;
    invInertia.z = 1.0f / c;
    invInertia.x = invA;
    buildCollisionInfo();
}
