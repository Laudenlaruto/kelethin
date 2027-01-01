// LavaTractor::set (unit main/LavaTractor), on its own.
#include "lavatractor.h"

// The tractor's mass, drag, hull and its four wheels.
void LavaTractor::set()
{
    baseMass = 2021.0f;
    sizeX = 152.0f;
    sizeZ = 250.0f;
    sizeY = 88.0f;
    setMassAndIBody();
    frontWidth = 79.0f;
    frontLength = 111.0f;
    backWidth = 113.0f;
    backLength = 96.0f;
    rollLimit = 15.0f;
    pitchLimit = 25.0f;
    steerRate = 105.0f;
    steerSlow = 40.0f;
    steerFast = 26.0f;
    grip = 27.429541f;
    slideFactor = 0.8999999762f;
    drag = -1.616773f;
    slideDrag = -5.925798893f;
    patchBase = 2.389903784f;
    leanMax = 16.269703f;
    leanMin = 2.0f;
    centreY = 0;
    centreZ = 0;
    floats = 0;
    wheelCount = 0;
    addWheel("wheelfrnt.vif", 1, 1.0f, 31.0f, -89.0f, -19.0f);
    addWheel("wheelbk.vif", 1, 0.0f, 47.0f, 63.0f, -19.0f);
    addWheel("wheelbk.vif", 1, 0.0f, -47.0f, 63.0f, -19.0f);
    addWheel("wheelfrnt.vif", 1, 1.0f, -31.0f, -89.0f, -19.0f);
    springKinds[0].travel = 0.4102564f;
    springKinds[0].stiffness = 14248.0f;
    springKinds[0].damping = 2004.0f;
    springKinds[0].rebound = 1.0f;
    springKinds[1].travel = 0.4102564f;
    springKinds[1].stiffness = 14737.0f;
    springKinds[1].damping = 2131.0f;
    springKinds[1].rebound = 1.006972f;
    springs[0] = &springKinds[0];
    springs[1] = &springKinds[1];
    springs[2] = &springKinds[1];
    springs[3] = &springKinds[0];
    torqueFactor = 7.905735f;
    gearRatio = 0.632904f;
    engineBrake = 0.007000999991f;
}
