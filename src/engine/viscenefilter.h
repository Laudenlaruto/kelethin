// Which actors a query, a pick or a collision leaves out.
#ifndef VISCENEFILTER_H
#define VISCENEFILTER_H

#include "../ptrint.h"
#include "viscenefwd.h"

class VISceneFilter {
public:
    VISceneFilter();
    virtual int FilterActor(VIScene &scene, ptrint actor);
    int Init();
    int Init(ptrint a);
    ptrint GetActor();
    int GetSprite();
    int GetAttachment();

    ptrint mask;                // 0x00
    ptrint actor;               // 0x04: the last one that was hit
    int sprite;                 // 0x08: and its sprite
    int attachment;             // 0x0C: and which part of that
    // The table of the virtual functions is at 0x10.
};

class VIActorFilter {
public:
    VIActorFilter();
    virtual int FilterActor(VIScene &scene, ptrint index);
    int Init();
    int Init(ptrint index);

    ptrint mask;                // 0x00
};

// Actors that are not only indoors.
class VISceneOutdoorsFilter : public VISceneFilter {
public:
    virtual int FilterActor(VIScene &scene, ptrint actor);
};

// What VIWalkCamera does not see as an obstacle: characters and the actor `mask` (viwalkcamerafilter.cpp).
class VIWalkCameraFilter : public VISceneFilter {
public:
    virtual int FilterActor(VIScene &scene, ptrint actor);
};

// Lets VIWalkControl stand on everything but characters (viwalkfloorfilter.cpp).
class VIWalkFloorFilter : public VISceneFilter {
public:
    virtual int FilterActor(VIScene &scene, ptrint actor);
};

// What the plants of VIRadialFloraSystem do not grow on (viradialflorasystem.cpp).
class VIRadialFloraFilter : public VIActorFilter {
public:
    virtual int FilterActor(VIScene &scene, ptrint actor);
};

// What the drops of VIAtmosphere do not fall on (viatmosphere.cpp).
class WeatherFilter : public VISceneFilter {
public:
    virtual int FilterActor(VIScene &scene, ptrint actor);
};

#endif
