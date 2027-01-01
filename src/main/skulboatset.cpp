// SkulBoat::set (unit main/SkulBoat), on its own.
#include "boat.h"

// The boat's mass, drag and hull tuning.
void SkulBoat::set()
{
    baseMass = 10000.0f;
    sizeZ = 250.0f;
    sizeX = 120.0f;
    sizeY = 120.0f;
    setMassAndIBody();
    frontWidth = 50.0f;
    frontLength = 50.0f;
    backWidth = 50.0f;
    backLength = 50.0f;
    rollLimit = 15.0f;
    pitchLimit = 25.0f;
    floats = 1;
    steerRate = 150.0f;
    steerSlow = 45.0f;
    steerFast = 30.0f;
    grip = 45.0f;
    slideFactor = 0.8999999762f;
    drag = -0.04999999702f;
    slideDrag = -0.09999999404f;
    patchBase = 1.099999905f;
    leanMax = 40.0f;
    leanMin = 2.0f;
    centreY = 0;
    springKinds[0].travel = 0.46153844f;
    springKinds[0].stiffness = 90000.0f;
    springKinds[0].damping = 5000.0f;
    springKinds[0].rebound = 1.0f;
    springKinds[1].travel = 0.46153844f;
    springKinds[1].stiffness = 90000.0f;
    springKinds[1].damping = 5000.0f;
    springKinds[1].rebound = 1.0f;
    springs[0] = &springKinds[0];
    springs[1] = &springKinds[1];
    springs[2] = &springKinds[1];
    springs[3] = &springKinds[0];
    torqueFactor = 1.0f;
    centreZ = 0;
    wheelCount = 0;
    gearRatio = 1.0f;
    engineBrake = 0.04999999702f;
}
