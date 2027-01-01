// Small member functions of monsters, props and vehicles (stand-in classes; layouts only as far as used).
#include "../ptrint.h"
#include "creature.h"
#include "math3d.h"
#include "body.h"
#include "player.h"
#include "vehicle.h"
#include "lavatractor.h"
#include "vec.h"
#include "gameobject.h"
#include "monsters.h"

extern int frameNm;
void soundStopSound(int id);

void VehicleBodySphere::msg_collision(GameObject *o) { vehicle->msg_collision(o); }

int Orc::commanderValid()
{
    ListNode *n = list468.first;
    if (n && !(((GameObject *)n->object)->flags & 8))
        return 1;
    return 0;
}

int WoodElfSoldier::commanderValid()
{
    ListNode *n = f3C0.first;
    if (n && !(((GameObject *)n->object)->flags & 8))
        return 1;
    return 0;
}

int Skeleton::bIsCircular(Skeleton *a, Skeleton *b)
{
    if (!a)
        return 1;
    if (!a->f3C0.first)
        return 0;
    if (((Skeleton *)a->f3C0.first->object) == b)
        return 1;
    return bIsCircular(((Skeleton *)a->f3C0.first->object), b);
}

void Vehicle::queryGuessPosition(Point3 *a, Point3 *b)
{
    matTransform(a, &trialOrient, b);
    *a += trialPos;
}

void quatToMat(Matrix33 *m, Quat *q);

void Vehicle::stopGuessForce()
{
    getNewRotAndPos(&guessForce, &guessTorque, 0.016666666f, 0, 1);
    trialPos = pos;
    trialOrient = orient;
    vel = savedVel;
    spin = savedSpin;
    pos = savedPos;
    quat = savedQuat;
    quatToMat(&orient, &quat);
}

void Vehicle::changeOrientation(Point3 p)
{
    Quat half, out;
    half.x = p.x * 0.5f;
    half.y = p.y * 0.5f;
    half.z = p.z * 0.5f;
    half.w = 0.0f;
    quatMul(&out, &quat, &half);
    quat.x += out.x;
    quat.y += out.y;
    quat.z += out.z;
    quat.w += out.w;
    quatNormalize(&quat);
    quatToMat(&orient, &quat);
}

extern _worldHeader *world;
float worldTestForbidden(_worldHeader *w, Point3 at, float radius);

float Vehicle::rayHit(Point3 *pos, Point3 *unused, float scale, Point3 *out)
{
    float h = worldTestForbidden(world, *pos, 16.0f);
    float r = (-9999.0f);
    if (h != 1.0f) {
        h = worldFindHeight(world, *pos, 16.0f);
        h = pos->z - h;
        out->z = 1.0f;
        out->y = 0;
        out->x = 0;
        return h / scale;
    }
    return r;
}

int Vehicle::getClosestSeat(Point3 *p)
{
    // NONMATCHING (54/56 aligned): retail loads D_00482270 before the loop test and fills the branch delay slot with `best = -1`.
    int i = 1;
    float bestDist = 1e+5f;
    int best = -1;
    for (; i < seatCount; i++) {
        if (seatKey[i] == -1) {
            Point3 v;
            getSeatPosition(i, &v);
            float dx = v.x - p->x;
            float dy = v.y - p->y;
            float d = __builtin_sqrtf(dx * dx + dy * dy);
            if (d < bestDist) {
                bestDist = d;
                best = i;
            }
        }
    }
    return best;
}

static inline void clear(Point3 *p)
{
    p->x = 0.0f;
    p->y = 0.0f;
    p->z = 0.0f;
}

// Starts a guess of the vehicle's motion from where it is, with no force and no turning force yet.
void Vehicle::startGuessForce()
{
    savedVel = vel;
    savedSpin = spin;
    savedPos = pos;
    savedQuat = quat;
    clear(&guessForce);
    clear(&guessTorque);
}

float Vehicle::getEngineTorque()
{
    if (hold)
        return 0.0f;
    int i = (int)(rpm * 0.001f);
    int j = i + 1;
    if (i >= 10)
        i = 9;
    if (j >= 10)
        j = 9;
    float a = spec->torque[i];
    float b = spec->torque[j];
    float v = a + (b - a) * ((rpm - (float)(i * 1000)) * 0.001f);
    v *= throttle;
    if (throttle == 0.0f)
        v -= rpm * engineBrake;
    return v;
}

void Vehicle::GetPositionAndYaw(Point3 *a, Point3 *out, short *yaw)
{
    Point3 v;
    matTransform(&v, &orient, a);
    v += pos;
    *out = v;
    *yaw = iatan2(-orient.m[4], -orient.m[3]);
}

void Vehicle::RemoveNPCDriver(NPC *npc)
{
    locked = 0;
    npc->flags &= ~1;
    if (npc->findTagString("showName", 0))
        npc->flags |= 0x100000;
    npc->setState(0);
    npc->vehicle = 0;
}

void Vehicle::setMassAndIBody()
{
    float x = sizeX * 0.025641025f;
    float y = sizeY * 0.025641025f;
    float z = sizeZ * 0.025641025f;
    mass = baseMass;
    invMass = 1.0f / baseMass;
    inertia.y = baseMass * (x * x + y * y) * 0.08333333f;
    inertia.x = baseMass * (z * z + y * y) * 0.08333333f;
    inertia.z = baseMass * (x * x + z * z) * 0.08333333f;
    invInertia.y = 1.0f / inertia.y;
    invInertia.x = 1.0f / inertia.x;
    invInertia.z = 1.0f / inertia.z;
}

extern char levelName[];
extern "C" int strcmp(const char *, const char *);

void Vehicle::msg_poke(int id) { addPassenger(id); }

void Vehicle::Kick()
{
    if (strcmp(levelName + 0x51, "lava2") == 0) {
        removePassenger(0);
        removePassenger(1);
        removePassenger(2);
        removePassenger(3);
    }
}

void Vehicle::GetNPCPosition(Point3 *p, short *yaw)
{
    getSeatPosition(0, p);
    *yaw = iatan2(-orient.m[4], -orient.m[3]);
}

void Vehicle::msg_collision(GameObject *o)
{
    if ((o->flags & 0x40) && ((Player *)o)->vehicle)
        return;
    listOnewayLink(&hitList, LINKS(o), o);
}

int Vehicle::isPassenger(int key)
{
    int i;
    for (i = 0; i < seatCount; i++) {
        if (seatKey[i] == key)
            return 1;
    }
    return 0;
}

void Vehicle::AddNPCDriver(NPC *npc)
{
    locked = 1;
    npc->vehicle = this;
    npc->flags = (npc->flags | 1) & 0xFFEFFFFF;
}

int Vehicle::haveRoom()
{
    if (seatsTaken >= seatCount)
        return 0;
    if (boardDelay != 0.0f)
        return 0;
    return 1;
}

#include "gothtrap.h"

void HackDoor::setPassableState(bool b)
{
    AutoProp::setPassableState(b);
    flags |= 1;
}

extern "C" int sprintf(char *, const char *, ...);
void *lumpFindResource(char *lump, char *name);
void soundChangeSequenceVolume(int id, float v);
void soundMakePersistant(int id);

// Starts the idle and move loops; the move loop begins silent and both stay alive.
void LavaTractor::eventActivate()
{
    idleSound = soundPlaySequence((AnimationHeader *)lumpFindResource("tractor.lmp", "lavatractor_idle.anm"), (GameObject *)this, 1.0f);
    moveSound = soundPlaySequence((AnimationHeader *)lumpFindResource("tractor.lmp", "lavatractor_move.anm"), (GameObject *)this, 1.0f);
    soundChangeSequenceVolume(moveSound, 0.0f);
    soundMakePersistant(idleSound);
    soundMakePersistant(moveSound);
}

// Plays one of the three accelerate sounds.
void LavaTractor::eventGasOn()
{
    char buf[0x80];
    unsigned int rnd = ((GameObject *)this)->eRand();
    int index = (rnd % 3u) + 1;
    sprintf(buf, "lavatractor_accelerate%d.anm", index);
    AnimationHeader *res = (AnimationHeader *)lumpFindResource("tractor.lmp", buf);
    soundPlaySequence(res, (GameObject *)this, 1.0f);
}

// Plays one of the three decelerate sounds.
void LavaTractor::eventGasOff()
{
    char buf[0x80];
    unsigned int rnd = ((GameObject *)this)->eRand();
    int index = (rnd % 3u) + 1;
    sprintf(buf, "lavatractor_decelerate%d.anm", index);
    AnimationHeader *res = (AnimationHeader *)lumpFindResource("tractor.lmp", buf);
    soundPlaySequence(res, (GameObject *)this, 1.0f);
}

// A hard enough hit (the wall normal against the velocity) plays one of the three metal collision sounds.
void LavaTractor::eventCollisionWall(Point3 *vel, Point3 *normal)
{
    char buf[0x80];
    if (normal->x * vel->x + normal->y * vel->y + normal->z * vel->z < -2.6469669342042f) {
        unsigned int rnd = ((GameObject *)this)->eRand();
        int index = (rnd % 3u) + 1;
        sprintf(buf, "lavatractor_coll_metal%d.anm", index);
        soundPlaySequence((AnimationHeader *)lumpFindResource("tractor.lmp", buf), (GameObject *)this, 1.0f);
    }
}

// Cross-fades the idle and move loops by the engine speed.
void LavaTractor::eventCurRPM()
{
    if (driver == -1)
        return;
    soundChangeSequenceVolume(idleSound, 1.0f - throttle);
    soundChangeSequenceVolume(moveSound, throttle);
}

// Plays one of the three wheel-turn sounds.
void LavaTractor::eventSteeringChange()
{
    char buf[0x80];
    unsigned int rnd = ((GameObject *)this)->eRand();
    int index = (rnd % 3u) + 1;
    sprintf(buf, "lavatractor_wheel_turn%d.anm", index);
    AnimationHeader *res = (AnimationHeader *)lumpFindResource("tractor.lmp", buf);
    soundPlaySequence(res, (GameObject *)this, 1.0f);
}
void LavaTractor::eventDeActivate()
{
    soundStopSound(idleSound);
    soundStopSound(moveSound);
}

#include "webstrand.h"

// The strand lets go: the creature it held moves freely again, and the strand is over.
void Web::breakWeb()
{
    if (f0C && target.first) {
        GameObject *o = (GameObject *)target.first->object;
        if (o->flags & 0x20)
            ((Creature *)o)->slideSpeed = 0.0f;
    }
    f2C = 0;
}

