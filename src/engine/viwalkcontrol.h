// VIWalkControl: how something with legs moves through a scene (srs/VIWalkControl).
#ifndef VIWALKCONTROL_H
#define VIWALKCONTROL_H

#include "../ptrint.h"
#include "vimath.h"

class VIScene;
class VICSprite;

// what the feet stand on and what they stand in; "surface": the head is above it
enum {
    WALK_ONFLOOR = 0x0001,
    WALK_BLOCKED = 0x0002,
    WALK_WATER = 0x0004,
    WALK_WATERSURFACE = 0x0008,
    WALK_LAVA = 0x0010,
    WALK_LAVASURFACE = 0x0020,
    WALK_SLIME = 0x0040,
    WALK_SLIMESURFACE = 0x0080,
    WALK_TURNING = 0x0100,      // to targetHeading
    WALK_CAMERATURNS = 0x0200,
    WALK_SCENEFLOOR = 0x0400,   // not that of an actor
    WALK_MUD = 0x0800,
    WALK_MUDSURFACE = 0x1000,
    WALK_MUDFLOOR = 0x2000,
    WALK_UNDER = 0x0854,
    WALK_SURFACE = 0x10A8
};

// What the sprite is to do.
enum VIWalkAnimation {
    WALKANIMATION_STAND, WALKANIMATION_WALK, WALKANIMATION_BACK, WALKANIMATION_RUN, WALKANIMATION_TURNLEFT, WALKANIMATION_TURNRIGHT, WALKANIMATION_FALL,
    WALKANIMATION_LEFT = 10, WALKANIMATION_RIGHT, WALKANIMATION_SWIM, WALKANIMATION_FLOAT
};

// Where it is and how it moves.
class VIWalkPhysics {
public:
    VIVect3 GetSmoothLocation() const;

    long time;                  // 0x00
    VIVect3 location;           // 0x08
    VIVect3 angles;             // 0x14
    VIVect3 speed;              // 0x20
    VIVect3 turnSpeed;          // 0x2C
    VIVect3 force;              // 0x38
    VIVect3 turnForce;          // 0x44
#ifdef VIWALKCONTROL_BITS       // viwalkcontrol.cpp, which tests the bits by name; as a union it would change the order of loads and stores elsewhere
    union {
        int state;              // 0x50: WALK_*
        struct {                // the same bit by bit
            unsigned int onFloor : 1, blocked : 1, water : 1, waterSurface : 1, lava : 1, lavaSurface : 1, slime : 1, slimeSurface : 1;
            unsigned int turning : 1, unknown9 : 2, mud : 1, mudSurface : 1, mudFloor : 1;
        } in;
    };
#else
    int state;                  // 0x50: WALK_*
#endif
    float floorHeight;          // 0x54
    VIWalkAnimation animation;  // 0x58
    float lift;                 // 0x5C: what is left of a step
    float targetHeading;        // 0x60
    VIVect3 floorNormal;        // 0x64
};

class VIWalkControl {
public:
    static VIVect3 Gravity;
    static VIVect3 WGravity;

    VIWalkControl();
    int InitParms();
    int Init(const VIVect3 &location, const VIVect3 &direction, VIScene &scene);
    int SetLocation(const VIVect3 &place, const VIVect3 &turn, VIScene &scene);
    int Process(int check, VIScene &scene);
    int Walk(float x, float y);
    int Run(float x, float y);
    int Move(float x, float y);
    int ViewRelativeMove(const VIVect3 &view, float x, float y);
    int ViewRelativeWalk(const VIVect3 &view, float x, float y);
    int SetUpdatePhysics(VIWalkPhysics &physics, VIScene &scene);
    int CalcPitchRollToLandscape(VIVect3 &turn) const;
    int UpdateLocomotion(float seconds);
    int CalcFloor(VIScene &scene, VIVect3 &place, VIVect3 &floor);
    int UpdateSprite(VICSprite &sprite, VIScene &scene);
    int UpdatePhysics(float seconds);
    int Move(int check, VIScene &scene);
    int CalcFit(int check, VIScene &scene, VIVect3 &place, VIVect3 &floor, VIVect3 &ceiling);
    int InitIntermediate();
    int UpdateDirections();
    ~VIWalkControl();
    int IsUnderWater();
    int IsAtLiquidSurface();
    int IsInLava();
    int IsInSlime();
    int IsInMud();
    int IsUnderLiquid();
    int ClearForces();
    int SetPitchRange(float low, float high);
    int SetTargetHeading(float heading);
    int TurnLeft(float amount);
    int PitchDown(float amount);
    int SwimUp(float amount);
    int AutoPitch(float seconds);

    int interval;               // 0x000: milliseconds
    int longest;                // 0x004
    float moves;                // 0x008: slower than this is not moving
    float walkSpeed;            // 0x00C
    float runSpeed;             // 0x010
    float f014;
    float turnSpeed;            // 0x018
    float pitchSpeed;           // 0x01C
    float swimSpeed;            // 0x020
    float stepUp;               // 0x024
    float stepDown;             // 0x028
    float f02C;
    float clearance;            // 0x030: between floor and ceiling
    float radius;               // 0x034
    float height;               // 0x038
    float floorRadius;          // 0x03C
    float floorDrag;            // 0x040
    float airDrag;              // 0x044
    float liquidDrag;           // 0x048
    float turnDrag;             // 0x04C
    float pitchDrag;            // 0x050
    float probe;                // 0x054: how far above and below the place
    float walkFrom;             // 0x058: how far the stick must go
    float runFrom;              // 0x05C
    int hasGravity;             // 0x060
    ptrint sceneMask;           // 0x064: the actor that VISceneFilter leaves out, -1 for none
    float pitchLow;             // 0x068
    float pitchHigh;            // 0x06C
    float pitchRate;            // 0x070: per second, back into the range
    VIVect3 forward;            // 0x074
    VIVect3 side;               // 0x080
    VIVect3 look;               // 0x08C
    VIVect3 up;                 // 0x098
    VIWalkPhysics now;          // 0x0A8: the next one, worked out from the last one
    int flags;                  // 0x118
    float walkForce;            // 0x11C
    float runForce;             // 0x120
    float turnPower;            // 0x124
    float pitchPower;           // 0x128
    float swimForce;            // 0x12C
    VIWalkPhysics before;       // 0x130: the last one
};

#endif
