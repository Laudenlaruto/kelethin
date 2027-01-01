// Vehicles and their wheels (unit main/Vehicle). The boats are in boat.h, the lava tractor in lavatractor.h.
#ifndef VEHICLE_H
#define VEHICLE_H
#pragma interface       // the vtables, type infos and implicit destructors only come out where `#pragma implementation "vehicle.h"` asks for them

#include "creature.h"
#include "math3d.h"
#include "body.h"
#include "linepath.h"

void matRot(Matrix34 *m, int axis, short ang);
void matRot(Matrix33 *m, int axis, short ang);
void quatToMat(Matrix33 *m, Quat *q);
short iatan2(float y, float x);
void modelResetOptionalParams();

class NPC;
class Wheel;
class Vehicle;
class VehicleBodySphere;        // gameobject.h

extern Vehicle *vehicleList[];
extern int vehicleCount;

// The turret on a seat: its model, how the player who sits there has turned it, and where it is on the seat (0x130 bytes).
struct Rider {
    _modelHeader *model;        // 0x000
    _texture *texture;          // 0x004
    AnimationState8 anim;       // 0x008
    unsigned long chunks;       // 0x110: the active parts of the model
    float yaw;                  // 0x118: degrees
    float pitch;                // 0x11C: degrees, within 15
    Point3 offset;              // 0x120: relative to the seat
};

// The engine, from the table of the kinds of vehicles (0x40 bytes).
struct VehicleSpec {
    float ratio;                // 0x00
    float maxRpm;               // 0x04
    float torque[10];           // 0x08: what the engine gives at 0, 1000 ... 9000 turns
    float inertia;              // 0x30
    float f34;                  // 0x34
    float grip;                 // 0x38
    float f3C;                  // 0x3C
};
extern VehicleSpec allVehicleSpecs[];

// The spring a wheel hangs on.
struct WheelSpring {
    float travel;               // 0x00: its length, in metres
    float stiffness;            // 0x04
    float damping;              // 0x08
    float rebound;              // 0x0C: what the damping counts for while it stretches
};

// Where steam comes out of the body, and which way (the parameter "stack0=").
struct SmokeStack {
    Point3 at;                  // 0x00
    Point3 dir;                 // 0x0C
};

// The body's frame: x (row 0) to the right, -y (row 1) ahead, z (row 2) up. 39 units are a metre.
class Vehicle : public GameObject {
public:
    char lump[0x20];            // 0x4C: the name of the model's lump
    signed char steerTimer;     // 0x6C: frames until eventSteeringChange may come again
    signed char gasTimer;       // 0x6D: the same for eventGasOn and eventGasOff
    signed char hitTimer;       // 0x6E: the same for eventCollisionWall
    _modelHeader *model;        // 0x70
    _texture *texture;          // 0x74
    AnimationState8 anim;       // 0x78
    int f180;                   // 0x180: the wheels copy it
    unsigned long drawFlags;    // 0x188: the active parts of the model
    int lastMsgFrame;           // 0x190
    Point3 corner[4];           // 0x194: the corners of the collision box in the vehicle's own frame
    Point3 floorBox[4];         // 0x1C4: the same in the world
    Point3 edgeDir[4];          // 0x1F4: the normals of its sides in the vehicle's own frame
    Point3 topBox[4];           // 0x224: the same in the world
    Point3 steerDir;            // 0x254: where the AI wants to go
    Point3 savedVel;            // 0x260: vel, pos and spin before a guess (startGuessForce)
    Point3 savedPos;            // 0x26C
    Point3 savedSpin;           // 0x278
    Point3 trialPos;            // 0x284: where the guess puts it
    Point3 nose;                // 0x290: the middle of the front, which the AI steers along the path
    float mass;                 // 0x29C
    float invMass;              // 0x2A0
    float wheelLoad[8];         // 0x2A4: per wheel, how far its spring is pressed (0..1); 0 in the air
    float prevLoad[8];          // 0x2C4: the same a frame before
    float throttle;             // 0x2E4: 0..1
    float brake;                // 0x2E8: 0..1
    float rpm;                  // 0x2EC: the engine's speed
    float scriptSteer;          // 0x2F0: what amxControlVehicle steers in a cut scene
    float engineInertia;        // 0x2F4
    float drivenShare;          // 0x2F8: 1 / drivenWheels
    float patchBase;            // 0x2FC: how much of the grip is left across the wheel (scalePatchLimit)
    float patchLimit[8];        // 0x300: per wheel, the largest force it can pass to the ground
    float steer;                // 0x320: the angle of the front wheels, degrees
    float blockerSide;          // 0x324: how far to the side the vehicle in front is
    float boardDelay;           // 0x328: frames until somebody can get in again
    char pad32C[0x334 - 0x32C];
    float drivenWheels;         // 0x334: how many wheels the engine turns
    float lastRpm;              // 0x338
    float lineDist;             // 0x33C: how far the nose is off the AI's line
    float topSpeed;             // 0x340: at the engine's highest speed
    float boxRadius;            // 0x344: of the circle around the collision box
    float speed;                // 0x348
    char pad34C[0x350 - 0x34C];
    float speedTarget;          // 0x350: how fast the AI wants to go
    float lineWidth;            // 0x354: how far it may be off the line
    float steerRate;            // 0x358: degrees a second
    float steerSlow;            // 0x35C: the largest angle when standing
    float steerFast;            // 0x360: and from a speed of 15 on
    float grip;                 // 0x364
    float slideFactor;          // 0x368: the grip of a wheel in lava
    float drag;                 // 0x36C: per wheel, on the ground
    float slideDrag;            // 0x370: and in lava
    float baseMass;             // 0x374
    float sizeX, sizeY, sizeZ;  // 0x378: sizeZ is the length
    float centreY, centreZ;     // 0x384: the centre of mass
    float torqueFactor;         // 0x38C
    float gearRatio;            // 0x390
    float engineBrake;          // 0x394: how much of its speed the engine takes off the torque without throttle
    float pitchLimit;           // 0x398: degrees
    float rollLimit;            // 0x39C
    float frontWidth;           // 0x3A0: the collision box
    float frontLength;          // 0x3A4
    float backWidth;            // 0x3A8
    float backLength;           // 0x3AC
    float leanMax;              // 0x3B0: a wheel that leans this much (degrees) has no grip
    float leanMin;              // 0x3B4: and up to this much all of it
    float lastStick;            // 0x3B8
    int driver;                 // 0x3BC: who sits at the wheel, -1 for nobody
    int seatKey[4];             // 0x3C0: who sits in each seat, -1 for nobody
    int seatCount;              // 0x3D0
    int seatsTaken;             // 0x3D4
    int seatLoad[4];            // 0x3D8: 1 presses the body down for a frame when somebody gets in, -1 lifts it when he gets out
    int wheelCount;             // 0x3E8
    int boardedFrame[4];        // 0x3EC: the frame each player got in
    int offLine;                // 0x3FC: the AI goes back to its line
    int hold;                   // 0x400: it does not move and nobody can get in
    int f404;                   // 0x404
    int helpPending;            // 0x408: the driver is still to be told the buttons
    int waiting;                // 0x40C: for the other players to get in
    int scriptGas;              // 0x410: amxControlVehicle's
    int floats;                 // 0x414: bit 0: no gravity (the boats)
    short startHeading;         // 0x418
    Wheel *wheels[8];           // 0x41C: wheelCount of them
    Quat quat;                  // 0x43C
    Quat savedQuat;             // 0x44C
    Matrix33 orient;            // 0x45C
    Matrix33 trialOrient;       // 0x480
    Point3 vel;                 // 0x4A4: metres a second
    Point3 spin;                // 0x4B0
    Point3 inertia;             // 0x4BC
    Point3 invInertia;          // 0x4C8
    Point3 wheelOffset[8];      // 0x4D4: per wheel, where it sits relative to the body (x > 0: right side)
    Point3 wheelPos[8];         // 0x534: the same in the world
    Point3 down;                // 0x594
    Point3 contact[8];          // 0x5A0: per wheel, where it touches the ground
    Point3 local[8];            // 0x600: the same relative to the body
    Point3 startPos;            // 0x660
    Point3 wheelAxis[8];        // 0x66C: per wheel, the way it rolls
    Point3 groundNormal[8];     // 0x6CC: per wheel
    Point3 wheelVelocity[8];    // 0x72C: per wheel
    Point3 seatOffset[4];       // 0x78C: per seat, relative to the body
    Point3 aheadDir;            // 0x7BC: where the front points on the ground plane (doAI)
    Point3 torqueAcc;           // 0x7C8: accumulated this step
    Point3 forceAcc;            // 0x7D4
    Point3 guessForce;          // 0x7E0
    Point3 guessTorque;         // 0x7EC
    Point3 centre;              // 0x7F8
    VehicleSpec *spec;          // 0x804
    WheelSpring *springs[8];    // 0x808: per wheel, one of springKinds
    Rider *riders[4];           // 0x828: per seat, 0 without a turret
    VehicleBodySphere *spheres[8];  // 0x838: they cover the body
    ListHead hitList;           // 0x858: what ran into it
    int sphereCount;            // 0x85C
    int forced;                 // 0x860: an impulse hit it this frame
    int locked;                 // 0x864: an NPC drives it
    int reverse;                // 0x868
    int index;                  // 0x86C: its place in vehicleList
    int lastFrame;              // 0x870: of finalizePosition or Reset
    int backedUp;               // 0x874: backupJustForces has been done for this step
    int stackCount;             // 0x878
    SmokeStack stacks[4];       // 0x87C
    Vehicle *blocker;           // 0x8DC: the vehicle in front that is in the AI's way
    gameLinePathState path;     // 0x8E0: the line the AI follows
    WheelSpring springKinds[2]; // 0x918: front and back; the vehicle ends at 0x938

    Vehicle(Point3 at, short ang, char **tags, int placed);

    // _vt$7Vehicle, in order
    virtual ~Vehicle();                                                     // 0x08
    virtual void msg_run();                                                 // 0x20
    virtual void msg_draw();                                                // 0x28
    virtual void msg_collision(GameObject *o);                              // 0x30
    virtual int msg_getPokeName(unsigned short *out, int key);              // 0x68
    virtual void msg_poke(int id);                                          // 0x70
    virtual void GetPlayerPosition(int key, Point3 *pos, short *heading);   // 0x88: the first of its own
    virtual void GetNPCPosition(Point3 *p, short *yaw);                     // 0x90
    virtual void GetPositionAndYaw(Point3 *a, Point3 *out, short *yaw);     // 0x98
    virtual void eventActivate();                                           // 0xA0
    virtual void eventDeActivate();                                         // 0xA8
    virtual void eventGasOn();                                              // 0xB0
    virtual void eventGasOff();                                             // 0xB8
    virtual void eventCurRPM();                                             // 0xC0
    virtual void eventCollisionGround();                                    // 0xC8
    virtual void eventCollisionWall(Point3 *vel, Point3 *normal);           // 0xD0
    virtual void eventSteeringChange();                                     // 0xD8
    virtual void set() = 0;                                                 // 0xE0: mass, sizes, springs of the kind
    virtual int doMyUniqueForces();                                         // 0xE8: nonzero instead of suspension, driveline and doMisc

    void Reset(int kind);
    void processParams(char **params);
    void refreshSettings();
    void setMassAndIBody();
    void SetHold(int v);

    // Who sits in it
    void AddNPCDriver(NPC *npc);
    void RemoveNPCDriver(NPC *npc);
    int haveRoom();
    int isPassenger(int key);
    void addPassenger(int id);
    void removePassenger(int id);
    void Kick();
    void getSeatPosition(int seat, Point3 *pos);
    int getClosestSeat(Point3 *p);

    // A step
    void startForces();
    void doAI();
    Vehicle *getBlockingVehicle(float *side);
    void doSteering();
    void doBrakes();
    void doThrottle();
    void doSuspension();
    void doDriveline();
    void doDifferential();
    void doMisc();
    float getEngineTorque();
    float scalePatchLimit(int wheel, Point3 *dir);
    void addWheel(char *name, int driven, float steer, float x, float y, float z);

    // The body
    void accumForceAndTorque(Point3 *at, Point3 *force, int guess);
    void getNewRotAndPos(Point3 *force, Point3 *torque, float dt, int a, int guess);
    void changeOrientation(Point3 p);
    Point3 getParticleVelocity(Point3 *at);
    int finalizePosition();
    void startGuessForce();
    void stopGuessForce();
    void queryGuessPosition(Point3 *a, Point3 *b);
    void backupJustForces();
    void backup();

    // What it hits
    void buildCollisionInfo();
    void buildCollisionBox();
    float rayHit(Point3 *pos, Point3 *dir, float len, Point3 *out);
    int checkWallCollision();
    int checkVehicleCollision();
    void resolveCreatureCollisions();
    void addImpulse(Point3 *f, Point3 *at, int apply);
    int impulse(Point3 *at, Point3 *normal, Point3 *vel, float bounce, int keepBackup, int flat);
    int dualImpulse(Vehicle *a, Vehicle *b, Point3 *at, Point3 *normal);
};

// 0x1B8 bytes
class Wheel : public GameObject {
public:
    _modelHeader *model;        // 0x4C
    _texture *texture;          // 0x50
    AnimationState8 anim;       // 0x54
    int f15C;                   // 0x15C: the vehicle's f180
    unsigned long drawFlags;    // 0x160: the active parts of the model
    float groundRpm;            // 0x168: the speed the ground gives it
    float rpm;                  // 0x16C
    float angle;                // 0x170: how far it has turned, degrees
    float steer;                // 0x174: how much of the vehicle's steering it takes (0 or 1)
    float wheelRadius;          // 0x178: metres
    float circumference;        // 0x17C
    int index;                  // 0x180: this wheel's slot in its vehicle
    int driven;                 // 0x184: the engine turns this wheel
    int inWater;                // 0x188: or in lava
    Vehicle *vehicle;           // 0x18C
    Matrix33 orient;            // 0x190

    Wheel(char *name, int driven, float steer, Vehicle *vehicle, int index);

    // _vt$5Wheel, in order
    virtual ~Wheel();           // 0x08
    virtual void msg_run();     // 0x20
    virtual void msg_draw();    // 0x28

    void ModifyRPM(float v);
    void Reset();
    void SetNaturalRPM();
    void FinalizePosition();
};

#endif
