// Unit main/Container.
#include "../ptrint.h"
#include "gameobject.h"
#include "trigger.h"
#include "timer.h"
#include "trap.h"
#include "container.h"
#include "playergold.h"
#include "monsters.h"
#include "player.h"
#include "vec.h"
#include "map.h"
#include "attribute.h"
#include "insphere.h"
inline float lengthSq(const Point3 &a) { return a.x * a.x + a.y * a.y + a.z * a.z; }
inline Point3 operator*(float s, const Point3 &a) { return Point3(s * a.x, s * a.y, s * a.z); }

void objectAddToRunList(GameObject *obj);
extern GameObject::resourceMap *chestResourceList[];
int MC_Busy(void);
int DLG_CheckMutex();
void MC_SaveGameBrowser(int player);

// A glowing halo sprite that pulses with the frame counter (orange for sparks).
void Sparks::msg_draw()
{
    float f = isin(frameNm << 10) * 250.0f;
    P_FaceSprite(pos, 5.0f, f + 12583.0f, 0xFF, 0xC8, 0x32, 0x80, haloTexture1, (short)(frameNm << 9), 3);
}

// The same halo in blue.
void IceBall::msg_draw()
{
    float f = isin(frameNm << 10) * 250.0f;
    P_FaceSprite(pos, 5.0f, f + 8000.0f, 0x32, 0x64, 0xFF, 0x80, haloTexture1, (short)(frameNm << 9), 3);
}

// Swings on and off while active; at either end it sends the actions (on, or off when it was swinging down), unless the
// "onOnly" or "offOnly" tag forces the side, and leaves itself ready (flag 0x100000) when not forced.
void Lever::msg_run()
{
    int changed = 0;
    if (active) {
        level += dir * 1.5f * 0.016666666f;
        if (level >= 1.0f) {
            level = 1.0f;
            changed = 1;
        }
        if (level < 0.0f) {
            level = 0.0f;
            changed = 1;
        }
        if (changed) {
            int on;
            int forced = 0;
            objectRemoveFromRunList(this);
            active = 0;
            on = dir == 1;
            if (findTagInt("onOnly", 0)) {
                on = 1;
                forced = 1;
            }
            if (findTagInt("offOnly", 0)) {
                on = 0;
                forced = 1;
            }
            objectDoMyActions(this, on);
            dir *= -1;
            if (!forced)
                flags |= 0x100000;
        }
    }
}

// Loads its level, flags, direction and whether it still swings (back in the run list when it does).
int Lever::msg_load(char *buf)
{
    char *start = buf;
    buf += 4;
    float v = *(float *)(buf - 4);
    buf += 4;
    int fl = *(int *)(buf - 4);
    buf += 1;
    level = v;
    flags = fl;
    signed char c = *(signed char *)(buf - 1);
    buf += 1;
    dir = c;
    signed char d = *(signed char *)(buf - 1);
    active = d;
    if (d != 0)
        objectAddToRunList(this);
    return buf - start;
}

void worldSetDoorCollision(_worldHeader *w, int door, int on);
void worldMoveDoor(_worldHeader *w, int door, Point3 pos, short heading);

// Loads whether the door is open; an open one is moved up out of the way (300 units below its closed place) and drops
// the ready flag.
int DoorSecret::msg_load(char *buf)
{
    char *start = buf;
    buf++;
    char c = buf[-1];
    open = c;
    if (c) {
        worldSetDoorCollision(world, door, 0);
        worldMoveDoor(world, door, Point3(0.0f, 0.0f, -300.0f), 0);
        flags &= 0xFFEFFFFF;
    }
    return buf - start;
}

// Loads whether it is lit (and how); a lit savepoint switches its light on and floats, and always rejoins the run list.
int Savepoint::msg_load(char *buf)
{
    char *start = buf;
    buf += 4;
    int v = *(int *)(buf - 4);
    buf++;
    litFrames = v;
    if (v) {
        lightActivate(&light);
        active = 1;
        parts = modelGetActiveChunks((_modelHeader *)resources[1].anim, 1);
        anim.count = 0;
        animAdd(&anim, (AnimationHeader *)lumpFindResource("savepnt.lmp", "float.anm"), 3);
    }
    objectAddToRunList(this);
    int b1 = (signed char)buf[-1];
    buf++;
    saved = b1;
    int b2 = (signed char)buf[-1];
    playersLeft = b2;
    if (litFrames)
        saved = 1;
    return buf - start;
}

// Saves its five names (through the string pool), its size and its flags.
int Container::msg_save(char *buf)
{
    char *start = buf;
    *(int *)buf = objectSaveAddToStringPool(lumpName);
    buf += 4;
    *(int *)buf = objectSaveAddToStringPool(modelName);
    buf += 4;
    *(int *)buf = objectSaveAddToStringPool(textureName);
    buf += 4;
    *(int *)buf = objectSaveAddToStringPool(brokenModel);
    buf += 4;
    *(int *)buf = objectSaveAddToStringPool(brokenTexture);
    buf += 4;
    *(short *)buf = (short)radius;
    buf += 2;
    *(short *)buf = (short)height;
    buf += 2;
    *(int *)buf = contents;
    buf += 4;
    return buf - start;
}

void matMakeTransYaw(Matrix34 *m, Point3 pos, short yaw);

// Draws its model (model, texture texture) with a shadow, turned a quarter turn from its heading.
void Container::msg_draw()
{
    Matrix34 mat;
    matMakeTransYaw(&mat, pos, heading + 0x4000);
    _drawRecord *rec = modelDrawShadow(model, 1, &mat, 0, 1);
    modelDraw(model, texture, 1, pos, &mat, 0, -1, rec, 0);
}

void matRot(Matrix34 *m, int axis, short ang);

// Draws the eyeball and its lid, tilted by the pitch tag and centred on half its height.
void CdEyeball::msg_draw()
{
    struct { float m[16]; } m44;    // retail reserves a 4x4 for the 3x4 transform
    Point3 at = pos;
    matMakeTransYawScale((Matrix34 *)&m44, at, heading, speedScale);
    matRot((Matrix34 *)&m44, 1, pitch);
    Point3 mid(pos.x, pos.y, pos.z + height * 0.5f);
    modelDraw((_modelHeader *)resources[3].anim, (_texture *)resources[4].anim, 1, mid, (Matrix34 *)&m44, 0, activeChunks, 0, 0);
    modelDraw((_modelHeader *)resources[1].anim, (_texture *)resources[2].anim, 1, mid, (Matrix34 *)&m44, 0, activeChunks, 0, 0);
}

// Looks at its first enemy, never turning more than 0x1770 away from its resting heading.
void CdEyeball::msg_run()
{
    objectActivationCheck(0x258);
    updateEnemy();
    if (enemies.first)
        turnToFace(0, ((GameObject *)enemies.first->object)->pos);
    int cur = restHeading;
    int diff = (short)(cur - heading);
    if (diff > 0x1770)
        heading = cur - 0x1770;
    else if (diff < -0x1770)
        heading = cur + 0x1770;
}
GameObject *objectFindObject(char *name);

// Names the poke the same as its target does.
int PokeReflector::msg_getPokeName(unsigned short *buf, int who)
{
    *buf = 0;
    if (findTagString("target", 0)) {
        GameObject *o = objectFindObject(findTagString("target", 0));
        if (o)
            return o->msg_getPokeName(buf, who);
    }
#ifdef FAYDARK_PC
    return 0;                   // the original returns nothing here
#endif
}

void objectFindObject(char *name, GameObject **out, int mode);

// Passes the poke on to everything its target names.
void PokeReflector::msg_poke(int who)
{
    GameObject *found[16];
    if (findTagString("target", 0)) {
        objectFindObject(findTagString("target", 0), found, 0x10);
        for (int i = 0; found[i]; i++)
            found[i]->msg_poke(who);
    }
}

// Draws the door's model turned half way round, then rolled by roll about the x axis.
void RollDoor::msg_draw()
{
    Matrix34 mat;
    _modelHeader *model = (_modelHeader *)resources[1].anim;
    _texture *tex = (_texture *)resources[2].anim;
    matMakeTransYaw(&mat, pos, heading - 0x8000);
    matRot(&mat, 0, roll);
    modelDraw(model, tex, 3, pos, &mat, 0, -1, 0, 0);
}

float evalHermite(float t, float p0, float p1, float m0, float m1);

// Draws the handle, swung about the x axis by how far it is thrown.
void Lever::msg_draw()
{
    Matrix34 mat;
    _modelHeader *model = (_modelHeader *)resources[1].anim;
    _texture *tex = (_texture *)resources[2].anim;
    matMakeTransYaw(&mat, pos, heading);
    matRot(&mat, 0, (short)evalHermite(level, -7000.0f, 7000.0f, 0.0f, 0.0f));
    modelDraw(model, tex, 3, pos, &mat, 0, -1, 0, 0);
}

float icos(int a);
float isin(int a);

// Names the poke "PullLever" or "PushLever" by which side of the handle the player stands on.
int Lever::msg_getPokeName(unsigned short *buf, int who)
{
    Point3 p = player[who].creature->pos;
    Point3 fwd(icos(heading - 0x4000), isin(heading - 0x4000), 0.0f);
    Point3 d = p - pos;
    if (dot(d, fwd) * dir > 0.0f)
        ustrcpy(buf, textGetString("PullLever"));
    else
        ustrcpy(buf, textGetString("PushLever"));
    return 1;
}

int worldGetDoorHeight(_worldHeader *w, int door);

// Loads its door, speed, state and whether it is moving; a moving one rejoins the run list and drops the ready flag.
int RollDoor::msg_load(char *buf)
{
    char *start = buf;
    int a = *(int *)((buf += 4) - 4);
    int b = *(int *)((buf += 4) - 4);
    float c = *(float *)((buf += 4) - 4);
    int d = *(int *)((buf += 4) - 4);
    door = b;
    opening = a;
    speed = c;
    openFrames = d;
    worldSetDoorCollision(world, (short)b, 1);
    doorHeight = worldGetDoorHeight(world, door);
    if (opening) {
        flags &= 0xFFEFFFFF;
        objectAddToRunList(this);
    }
    return buf - start;
}

// Loads its swing speed, its direction and its angle; one that is swinging rejoins the run list and drops the ready flag.
int DoorSwing::msg_load(char *buf)
{
    char *start = buf;
    int a = *(short *)((buf += 2) - 2);
    angle = a;
    int b = *(short *)((buf += 2) - 2);
    side = b;
    float c = *(float *)((buf += 4) - 4);
    speed = c;
    if (a) {
        flags &= 0xFFEFFFFF;
        worldSetDoorCollision(world, door, 0);
        flags |= 1;
        objectAddToRunList(this);
    }
    unsigned char u = side;
    float zero = 0.0f;
    Point3 p;
    p.x = zero;
    p.y = zero;
    p.z = zero;
    int dir = (signed char)u;
    worldMoveDoor(world, door, p, (short)(angle * dir));
    return buf - start;
}

// Poked: drops the ready flag and, if it has a door, starts opening with the stone door sound.
void RollDoor::msg_poke(int who)
{
    flags &= 0xFFEFFFFF;
    if (door >= 0) {
        objectAddToRunList(this);
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "door_stn_open.anm"), this, 1.0f);
        opening = 1;
    }
}

extern char levelName[];
char *strstr(const char *s, const char *sub);

// Runs: swings by its speed, damped; on the gothic levels it bounces back at one end and everywhere else at the other, then
// stops once it is slow enough.
void DoorSwing::msg_run()
{
    float zero = 0.0f;
    angle = (short)((short)angle + speed);
    speed = speed * 0.98f;
    Point3 p;
    p.x = zero;
    p.y = zero;
    p.z = zero;
    if (strstr(levelName + 0x51, "gothic")) {
        if ((short)angle >= 0x43E9 && speed > zero)
            speed = -speed * 0.1f;
    } else {
        if ((short)angle >= 0x637D && speed > zero)
            speed = -speed * 0.74f;
    }
    worldMoveDoor(world, door, p, (short)angle * (signed char)side);
    if (fabsf(speed) < 1.0f)
        objectRemoveFromRunList(this);
}

// Runs: rolls up along its heading while speeding up, switches its collision off after 0x78 frames and stops after 0x96.
void RollDoor::msg_run()
{
    if (openFrames >= 0x79)
        worldSetDoorCollision(world, door, 0);
    if (openFrames++ >= 0x97) {
        objectRemoveFromRunList(this);
        flags |= 2;
    } else {
        pos.x -= icos(heading + 0x4000) * speed;
        pos.y -= isin(heading + 0x4000) * speed;
        roll = (short)(roll - speed * 200.0f);
        speed += 0.01f;
    }
}

void playerPlaySound(int who, int sound);
void hudSetInfoMessage(unsigned short *text, int time, int a, char b);

// Poked: a door with a "key" script only opens when that script allows it, else it says it is locked; once open it starts the stone door sound.
void DoorSecret::msg_poke(int who)
{
    if (findTagString("key", 0)) {
        if (scriptStart(findTagString("key", 0)) == 0) {
            playerPlaySound(who, 7);
            hudSetInfoMessage(textGetString("DoorLocked"), 0xB4, -1, 0);
            return;
        }
    }
    flags &= 0xFFEFFFFF;
    open = 1;
    objectAddToRunList(this);
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "door_stn_open.anm"), this, 1.0f);
    openFrame = frameNm;
}

// Poked: opens the save browser for the poker (unless a card access or dialog is busy), lights up and does its actions.
void Savepoint::msg_poke(int who)
{
    if (!MC_Busy() && !DLG_CheckMutex()) {
        saving = 1;
        MC_SaveGameBrowser(who);
        lightActivate(&light);
        active = 1;
        objectDoMyActions(this, 1);
    }
}

extern int nmPlayersAlive;
extern int playersAlive[4];
int netPlayerIsLocal(int player);

// Counts the living players within 120 units (nmNear, and localNear if one of them is local); playersLeft latches once nobody is within 150.
// nmReady is the count, or -1 when a player whose creature has flag 0x400000 is about too.
void Savepoint::updatePlayersReady()
{
    int near = 0;
    int inner = 0;
    int flagged = 0;
    nmNear = 0;
    nmReady = 0;
    localNear = 0;
    for (int i = 0; i < nmPlayersAlive; i++) {
        GameObject *c = player[playersAlive[i]].creature;
        if (c && (c->flags & 0x400000))
            flagged = 1;
        int d = (int)distSq(&c->pos, &pos);
        if (d < 0x3840) {
            if (netPlayerIsLocal(playersAlive[i]))
                localNear = 1;
            near++;
            nmNear++;
        }
        inner += d < 0x57E4;
    }
    if (playersLeft == 0 && inner == 0)
        playersLeft = 1;
    nmReady = near;
    if ((char)near && flagged)
        nmReady = -1;
}

extern ParticleDef teleportParticle1, teleportParticle2;

// A random number from -0.5 to 0.5.
static inline float randomCentered(GameObject *o) { return (int)o->eRand() * 0.0000152587890625f + -0.5f; }

// Sprays two kinds of particles over the pad every frame, scattered across its width and a 65-unit-high column.
void Teleporter::msg_run()
{
    objectActivationCheck(600);
    for (int i = 0; i < 1; i++) {
        Point3 p;
        float r = randomCentered(this);
        p.x = icos(heading) * r * 27.0f * 2.0f;
        p.y = isin(heading) * r * 27.0f * 2.0f;
        p.z = randomCentered(this) * 65.0f * 2.0f + 65.0f;
        p += pos;
        Point3 v(0.0f, 0.0f, 0.0f);
        P_AddParticle(&teleportParticle1, &p, &v, 0.0f);
    }
    for (int i = 0; i < 1; i++) {
        Point3 p;
        float r = randomCentered(this);
        p.x = icos(heading) * r * 27.0f * 2.0f;
        p.y = isin(heading) * r * 27.0f * 2.0f;
        p.z = randomCentered(this) * 65.0f * 2.0f + 65.0f;
        p += pos;
        Point3 v(0.0f, 0.0f, 0.0f);
        P_AddParticle(&teleportParticle2, &p, &v, 0.0f);
    }
}

// Draws the crystal (with a shadow); once poked (litFrames counts the frames) the ambient light is raised and a pulsing halo
// sprite is placed at its shadow point, where the crystal's light follows.
void Savepoint::msg_draw()
{
    if (litFrames) {
        int v = litFrames * 4 - 0x20;
        v = v >= 0x11 ? 0x10 : v;
        short amb[4] = {v, v, v, 0};
        lightSetAmbientOffset(amb);
    } else {
        static short offset[4] = {-0x20, -0x20, -0x20, 0};
        lightSetAmbientOffset(offset);
    }
    Matrix34 mat;
    matMakeTransYaw(&mat, pos, heading);
    _modelHeader *model = (_modelHeader *)resources[1].anim;
    _texture *tex = (_texture *)resources[2].anim;
    _drawRecord *rec = modelDrawShadow(model, 0, &mat, litFrames ? &anim : 0, 0);
    modelDraw(model, tex, 0, pos, &mat, litFrames ? &anim : 0, parts, rec, 0);
    if (litFrames) {
        Point3 at;
        float spin;
        modelGetShadowPos(model, &anim, pos, heading, modelGetNmShadowPoints(model) - 1, &at, &spin, 0, 1.0f);
        P_FaceSprite(at, 18.0f, isin(litFrames << 9) * 2000.0f + 18000.0f, 0x64, 0x64, 0xBC, 0x40, haloTexture2, 0, 2);
        *(Point3 *)&light.x = at;
        lightUpdatePosition(&light);
    }
    lightResetOptionalParams();
}

// Poked: drops the ready flag, shoves its door 8 units along x and does its actions.
void Switch::msg_poke(int who)
{
    flags &= 0xFFEFFFFF;
    Point3 p;
    p.z = p.y = 0.0f;
    p.x = 8.0f;
    worldMoveDoor(world, door, p, 0);
    objectDoMyActions(this, 1);
}

// Poked (when its contents flags say so): drops the ready flag and, if idle, starts its state 3 countdown of 0xB4 frames.
void Container::msg_poke(int who)
{
    if (contents & 4) {
        flags &= 0xFFEFFFFF;
        if (state == 0) {
            state = 3;
            objectAddToRunList(this);
            fuseLeft = 0xB4;
        }
    }
}

int sprintf(char *, const char *, ...);

// Poked: drops the ready flag, plays one of its two pull sounds and starts swinging.
void Lever::msg_poke(int who)
{
    char name[0x40];
    flags &= 0xFFEFFFFF;
    sprintf(name, "game_leverpull%d.anm", (eRand() & 1) + 1);
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), this, 1.0f);
    objectAddToRunList(this);
    active = 1;
}

// Names the poke "OpenDoor" unless the door is disabled.
int DoorSwing::msg_getPokeName(unsigned short *buf, int who)
{
    if (findTagInt("disable", 0))
        return 0;
    ustrcpy(buf, textGetString("OpenDoor"));
    return 1;
}

void worldFindDoorBoundingBox(_worldHeader *w, int door, Point3 *lo, Point3 *hi);
void worldSetDoorHeight(_worldHeader *w, int door, float height);
int strcmp(const char *a, const char *b);

// Runs: is pressed while an object (the one that its "keyObject" tag names, when it has one) stands on it. Pressed it sinks by a
// quarter a frame to one, released it rises back; the sound and the actions go out at each change of side.
void FloorSwitch::msg_run()
{
    GameObject *found[0x40];
    Point3 lo;
    Point3 hi;
    int pressed = 0;
    worldFindDoorBoundingBox(world, door, &lo, &hi);
    hi.z += 6.0f;
    objectFindInBox(lo, hi, found, 0x40);
    char *want = findTagString("keyObject", 0);
    for (int i = 0; found[i]; i++) {
        if (found[i]->flags & 1)
            continue;
        if (!want || (found[i]->findTagString("name", 0) && !strcmp(found[i]->findTagString("name", 0), want))) {
            pressed = 1;
            break;
        }
    }
    int changed = 0;
    switch ((signed char)isPressed) {
    case 0:
        if (pressed) {
            objectAddToRunList(this);
            char name[0x40];
            sprintf(name, "game_floorplt_dprss%d.anm", (eRand() & 1) + 1);
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), this, 1.0f);
            changed = isPressed = 1;
        } else if (sunk > 0.0f) {
            sunk -= 0.25f;
            Point3 p(0.0f, 0.0f, -sunk);
            worldMoveDoor(world, door, p, 0);
            worldSetDoorHeight(world, door, (float)doorHeight - sunk);
            if (sunk <= 0.0f)
                objectAddToMediumRunList(this);
        }
        break;
    case 1:
        if (pressed) {
            if (sunk < 1.0f) {
                sunk += 0.25f;
                Point3 p(0.0f, 0.0f, -sunk);
                worldMoveDoor(world, door, p, 0);
                worldSetDoorHeight(world, door, (float)doorHeight - sunk);
                if (sunk >= 1.0f)
                    objectAddToMediumRunList(this);
            }
        } else {
            isPressed = 0;
            changed = 1;
        }
        break;
    }
    if (changed) {
        int on = (signed char)isPressed == 1;
        if (findTagInt("onOnly", 0))
            on = 1;
        if (findTagInt("offOnly", 0))
            on = 0;
        objectDoMyActions(this, on);
    }
}

// Hurt: unless it is already breaking, a container that takes hits starts breaking (faster for a kind-0x800 hit), and one
// that only opens when hurt just opens.
void Container::msg_hurt(float damage, GameObject *from, int kind)
{
    if (state != 1) {
        if (contents & 4) {
            objectAddToRunList(this);
            state = 1;
            fuseLeft = 0;
            if (kind & 0x800)
                fuseLeft = 7;
        } else if (contents & 1) {
            objectAddToRunList(this);
            state = 1;
            fuseLeft = 0;
        }
    }
}

void usprintf(unsigned short *dst, unsigned short *fmt, float a, float b, float c, float d, float e, float f, float g,
              float h);

// Triggered on (counts up) or off (counts down): when the count reaches the "count" tag (1 without one) it does its
// actions, as on unless "onOnly" forces on or "offOnly" forces off.
void Counter::msg_trigger(int on)
{
    int target = findTagString("count", 0) ? findTagInt("count", 0) : 1;
    int hit = 0;
    if (on) {
        int n = count + 1;
        count = n;
        if (n == target)
            hit = 1;
    } else {
        int old = count;
        count = old - 1;
        hit = old == target;
    }
    if (hit) {
        int v = findTagInt("onOnly", 0) ? 1 : on;
        objectDoMyActions(this, findTagInt("offOnly", 0) ? 0 : v);
    }
}

// Names the poke "OpenChest" while it is closed and "PickUpGold" (with the amount) once open and not empty.
int Chest::msg_getPokeName(unsigned short *buf, int who)
{
    unsigned short tmp[200];
    if (!opened) {
        ustrcpy(buf, textGetString("OpenChest"));
        return 1;
    }
    if (gold > 0) {
        usprintf(tmp, textGetString("PickUpGold"), gold, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        ustrcpy(buf, tmp);
    }
    return 1;
}

Timer::Timer(Point3 pos, char **tags) : GameObject(pos, 0, tags)
{
    flags |= 3;
}

Counter::Counter(Point3 pos, char **tags) : GameObject(pos, 0, tags)
{
    flags |= 3;
}

// An invisible blocker: its radius (24, or from the "radius" and "radius2" tags) and, if "standable", a floor of height 1;
// a zero radius makes it hit nothing.
Blocker::Blocker(Point3 pos, short heading, char **tags) : GameObject(pos, 0, tags)
{
    radius = 24.0f;
    this->heading = heading;
    if (findTagString("radius", 0))
        radius = findTagInt("radius", 0);
    if (findTagString("radius2", 0))
        radius = findTagInt("radius2", 0);
    if (findTagInt("standable", 0)) {
        flags |= 0x10;
        height = 1.0f;
    }
    if (radius == 0.0f)
        flags |= 0x205;
    flags |= 2;
}

void objectAddToSlowRunList(GameObject *o);

Teleporter::Teleporter(Point3 pos, short heading, char **tags) : Creature(pos, heading, 0, 10000.0f, tags)
{
    state = 0;
    flags |= 0xF;
    objectAddToSlowRunList(this);
}

extern GameObject::resourceMap wallEyeResourceMap[];

CdEyeball::CdEyeball(Point3 pos, short heading, char **tags) : Creature(pos, heading, wallEyeResourceMap, 1.0f, tags)
{
    restHeading = heading;
    turnSpeed = 1.0f;
    pitch = findTagInt("pitch", 0);
    speedScale = 1.0f;
    int scale = findTagInt("scale", 0);
    if (scale)
        speedScale = scale * 0.01f;
    flags |= 9;
    objectAddToSlowRunList(this);
}

int worldCheckForWater(_worldHeader *w, Point3 pos, float radius, float *height);

Container::Container(Point3 pos, short heading, char **tags) : GameObject(pos, 0, tags)
{
    flags |= 0x10;
    this->heading = heading;
    fuseSound = -1;
    fuseLeft = 0;
    inWater = worldCheckForWater(world, this->pos, 12.0f, 0);
}

int worldFindClosestDoor(_worldHeader *w, Point3 pos);
void objectAddToDeleteList(GameObject *o);

// Binds itself to the closest door of the map; a part with none deletes itself.
WorldPart::WorldPart(Point3 pos, resourceMap *res, char **tags) : GameObject(pos, res, tags)
{
    flags |= 0x100003;
    if (findTagString("name", 0))
        flags &= ~0x100000;
    door = worldFindClosestDoor(world, this->pos);
    worldSetDoorCollision(world, door, 1);
    doorHeight = worldGetDoorHeight(world, door);
    if (door < 0)
        objectAddToDeleteList(this);
}

// Switch::Switch is in switchctor.cpp (it has this constructor inlined).

Trap::Trap(Point3 pos, short heading, char **tags) : GameObject(pos, 0, 0)
{
    radius = 24.0f;
    flags |= 0x400F;
    for (int i = 3; i >= 0; i--)
        wasInside[i] = 0;
    objectAddToSlowRunList(this);
}

// Hurts each player in its box once per visit (wasInside remembers, per player, who was in the box last frame).
void Trap::msg_run()
{
    GameObject *list[128];
    Point3 lo(pos.x - radius, pos.y - radius, pos.z - radius);
    Point3 hi(pos.x + radius, pos.y + radius, pos.z + radius);
    objectFindInBox(lo, hi, list, 128);
    char inside[4];
    for (int i = 0; i < 4; i++)
        inside[i] = 0;
    for (int i = 0; list[i]; i++) {
        Player *p = (Player *)list[i];
        if ((p->flags & 0x48) == 0x40) {
            inside[p->slot] = 1;
            if (!wasInside[p->slot])
                gameAttackResolver(list[i], this, 20.0f, 30.0f, 10000, 0, 0, 0, 0, false);
        }
    }
    for (int i = 0; i < 4; i++)
        wasInside[i] = inside[i];
}

void soundStopSound(int id);

// A sound that plays from a point in the world; it stops it when it goes.
PointSourceSound::PointSourceSound(Point3 pos, AnimationHeader *anim, void *data, int a, int b, float c)
    : GameObject(pos, 0, 0)
{
    sequence = anim;
    flags |= 0x4003;
    vag = data;
    f54 = a;
    range = b;
    volume = c;
    voice = -1;
    objectAddToSlowRunList(this);
}

PointSourceSound::~PointSourceSound()
{
    if (voice != -1)
        soundStopSound(voice);
}

int soundPlaySequence(AnimationHeader *h, Point3 at, float volume);
int soundPlaySound(_vagHeader *vag, Point3 *at, float rate, float volume, float delay);
void soundMakePersistant(int id);
void soundChangeSequenceVolume(int id, float volume);
void soundPan2D(int id, Point3 *at, float pan);

// Starts its sound when the player comes in range and stops it when they leave; while it plays, follows the volume.
void PointSourceSound::msg_run()
{
    int wasActive = inRange;
    inRange = objectActiveProcessing(this, inRange, range);
    if (wasActive == 0) {
        if (inRange) {
            if (voice != -1)
                soundStopSound(voice);
            if (sequence)
                voice = soundPlaySequence(sequence, pos, volume);
            if (vag)
                voice = soundPlaySound((_vagHeader *)vag, 0, 1.0f, volume, 0.0f);
            soundMakePersistant(voice);
        }
    }
    if (wasActive != 0) {
        if (inRange == 0) {
            if (voice != -1)
                soundStopSound(voice);
        }
    }
    if (voice != -1) {
        if (sequence)
            soundChangeSequenceVolume(voice, volume);
        if (vag)
            soundPan2D(voice, &pos, 1.3f);
    }
}

void objectAddString(char *name, GameObject *obj);

// A marker numbered in creation order and named "testLoc".
TestLocation::TestLocation(Point3 pos, short heading, char **tags) : GameObject(pos, 0, tags)
{
    static int locationNumber = 0;
    flags |= 3;
    index = locationNumber++;
    objectAddString("testLoc", this);
}

extern Point3 shite;

VehicleBodySphere::VehicleBodySphere(Vehicle *vehicle, float f, float r) : GameObject(shite, 0, 0)
{
    flags |= 0x4002;
    this->vehicle = vehicle;
    along = f;
    radius = r;
}

extern GameObject::resourceMap leverResourceMap[];

Lever::Lever(Point3 pos, int heading, char **tags) : GameObject(pos, leverResourceMap, tags)
{
    this->heading = heading;
    flags |= 0x100001;
    dir = 1;
}

PokeReflector::PokeReflector(Point3 pos, char **tags) : GameObject(pos, 0, tags)
{
    flags |= 0x100003;
}

Weather::Weather(int kind) : GameObject(Point3(0.0f, 0.0f, 0.0f), 0, 0)
{
    this->kind = kind;
}

// The first trigger starts the platform off, with a random shake time of 0x10 to 0x17 frames.
void FallPlatform::msg_trigger(int id)
{
    if (state == 0) {
        objectAddToRunList(this);
        int r = eRand() & 7;
        state = (GameObject *)1;
        shakeCut = r + 0x10;
    }
}

// Draws the chest's model and texture with a shadow, animated while its animation state has an animation.
void Chest::msg_draw()
{
    Matrix34 mat;
    _modelHeader *model = (_modelHeader *)resources[1].anim;
    _texture *tex = (_texture *)resources[2].anim;
    matMakeTransYaw(&mat, pos, heading + 0x4000);
    AnimationState *a = anim.count ? &anim : 0;
    _drawRecord *rec = modelDrawShadow(model, 1, &mat, a, 0);
    modelDraw(model, tex, 1, pos, &mat, a, parts, rec, 0);
}

extern ParticleDef fuseParticle asm("fuseParticle_007D7720");
extern ParticleDef smokeParticle asm("smokeParticle_007D7770");
void makeExplosion(Point3 at, float size);
void floorAdd(Point3 pos, short heading, float size, int a, int b);
void modelGetCharAttachmentPos(_modelHeader *m, Point3 at, short heading, AnimationState *anim, int n, Point3 *pos,
                               Point3 *dir, float scale);
void objectRadialDamage(GameObject *source, Point3 pos, int maxDamage, float inner, float outer, int kind, int minDamage,
                        int flags);

extern float worldDifficulty;
// A chest with a `bomb` smokes at its fuse attachment point and, 90 frames after openFrame, blows up: sound, explosion, radial
// damage, scorch mark and a light, then deletes itself. Otherwise it waits for its lid to be open.
void Chest::msg_run()
{
    animAdvanceAnimation(&anim, &pos, 0, 0);
    if (bomb) {
        Point3 at;
        modelGetCharAttachmentPos((_modelHeader *)resources[1].anim, pos, heading, 0, 0, &at, 0, 1.0f);
        Point3 v;
        inSphere(this, &v);
        if (v.z < 0.0f)
            v.z = -v.z;
        v *= 5.0f;
        v.z *= 5.0f;
        P_AddParticle(&fuseParticle, &at, &v, 0.0f);
        inSphere(this, &v);
        if (v.z < 0.0f)
            v.z = -v.z;
        v *= 1.28f;
        v.z *= 24.72f;
        P_AddParticle(&smokeParticle, &at, &v, 0.0f);
        if ((float)(frameNm - openFrame) > 90.0f) {
            Point3 e(pos.x, pos.y, pos.z + 14.7f);
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_we_explarrow_hit.anm"), this, 1.0f);
            makeExplosion(e, 2.0f);
            objectRadialDamage(this, pos, (int)((worldDifficulty - 2.0f) * 4.0f + 15.0f), 40.0f, 180.0f, 0x40800, 0, 0);
            Point3 q(pos.x, pos.y, pos.z + 1.0f);
            floorAdd(q, eRand(), 48.0f, 9, 0);
            new (blockAlloc(sizeof(LightEffect))) LightEffect(pos, 128.0f, 100.0f, 78.0f, -32.0f, 0.0f, 0.0f, 0.0f, 0.0f, 168.0f, 60.0f, 1.0f, 0.35f);
            delete this;
        }
    } else if (anim.status & 0x80) {
        opened = 2;
        objectDoMyActions(this, 1);
        objectRemoveFromRunList(this);
    }
}

extern ParticleDef trailParticle asm("trailParticle_007D7540");
void lightUpdatePosition(Light *l);

void P_FaceSprite(Point3 at, float size, float spin, int r, int g, int b, int a, _texture *tex, short blend, int mode);

// Loads what msg_save wrote and looks the model and texture up in the lump.
int Container::msg_load(char *buf)
{
    char *start = buf;
    lumpName = (char *)objectSaveGetFromStringPool(*(int *)((buf += 4) - 4));
    modelName = (char *)objectSaveGetFromStringPool(*(int *)((buf += 4) - 4));
    textureName = (char *)objectSaveGetFromStringPool(*(int *)((buf += 4) - 4));
    brokenModel = (char *)objectSaveGetFromStringPool(*(int *)((buf += 4) - 4));
    brokenTexture = (char *)objectSaveGetFromStringPool(*(int *)((buf += 4) - 4));
    radius = *(short *)((buf += 2) - 2);
    height = *(short *)((buf += 2) - 2);
    contents = *(int *)((buf += 4) - 4);
    model = (_modelHeader *)lumpFindResource(lumpName, modelName);
    texture = (_texture *)lumpFindResource(lumpName, textureName);
    if (contents & 4)
        flags |= 0x100000;
    return buf - start;
}

// Started by a trigger: runs for the "time" tag's seconds, then does the actions of the id.
void Timer::msg_trigger(int id)
{
    objectAddToRunList(this);
    int t = findTagInt("time", 0);
    on = id;
    framesLeft = t * 60;
}

void Timer::msg_run()
{
    if (--framesLeft <= 0) {
        objectDoMyActions(this, on);
        objectRemoveFromRunList(this);
    }
}

extern char netNetworkMode;

// A player walking into it pushes it along, unless his own push is already moving it faster.
void Container::msg_collision(GameObject *other)
{
    Player *c = (Player *)other;
    if (netNetworkMode == 0 && (other->flags & 0x40) && !(contents & 8) && c->f471 == 0) {
        Point3 d(c->walkVel.x, c->walkVel.y, 0.0f);
        float r = 1.0f / sqrtf(d.x * d.x + d.y * d.y);
        d.x *= r;
        d.y *= r;
        if (pushVel.x * d.x + pushVel.y * d.y < 52.0f) {
            pushVel.x += c->walkVel.x * 0.52f;
            pushVel.y += c->walkVel.y * 0.52f;
        }
        objectAddToRunList(this);
    }
}

void objectUpdateInGrid(GameObject *o);

// Burns for `seconds`; the owner it is linked to decides whether it also hits what stands on it.
FireTrail::FireTrail(Point3 pos, Point3 dir, int kind, GameObject *owner, float seconds) : GameObject(pos, 0, 0)
{
    flags |= 0x421A;
    if (owner)
        listOnewayLink(&this->owner, LINKS(owner), owner);
    radius = 12.0f;
    height = 12.0f;
    if (this->owner.first && (((GameObject *)this->owner.first->object)->flags & 0x40)) {
        flags |= 0x800;
        objectUpdateInGrid(this);
        radius = 28.0f;
    }
    otherEnd = dir;
    this->kind = kind;
    endFrame = frameNm + (int)(seconds * 60.0f);
    objectAddToRunList(this);
}

// Lasts `seconds`, and flags the creature its owner is hurting (the first one on its list).
UnholyAura::UnholyAura(Point3 pos, GameObject *owner, float seconds, _vagHeader *sound) : GameObject(pos, 0, 0)
{
    flags |= 0x4001;
    if (owner)
        listOnewayLink(&this->owner, LINKS(owner), owner);
    objectAddToRunList(this);
    startFrame = frameNm;
    fading = -1;
    glow = 0;
    seconds *= 60.0f;
    endFrame = (int)(frameNm + seconds);
    if (this->owner.first)
        ((Creature *)this->owner.first->object)->timers[12] = 1;
}

extern GameObject::resourceMap crystalResourceMap[];

#include "lightset.h"

// A crystal that saves the game when poked: a white-blue light that stays off until it is activated.
Savepoint::Savepoint(Point3 pos, short h, char **tags) : GameObject(pos, crystalResourceMap, tags),
      light(pos, 140, 140, 300, -16, 0.0f, 0.0f)
{
    c28 = 0x24;
    flags |= 0x100008;
    saving = 0;
    saved = 0;
    playersLeft = 0;
    lightDeactivate(&light);
    map::addIcon(&pos, 0, "crystal", 0, 0, 0, 0, 0);
    animInitState(&anim);
    parts = modelGetActiveChunks((_modelHeader *)resources[1].anim, 0);
    heading = h;
    objectAddToRunList(this);
    active = 1;
}

void matRot(Matrix34 *a, int axis, short angle);
void matTrans(Matrix34 *a, float x, float y, float z);

// Draws the weapon that hangs in it, with its halo.
void WeaponRack::msg_draw()
{
    item::description *d = &weapon;
    _modelHeader *model = (_modelHeader *)item::globalItem[item::getProxyMeshId(d)].resource0;
    _texture *tex = (_texture *)item::globalItem[item::getProxyMeshId(d)].resource1;
    Matrix34 mat;
    matMakeTransYaw(&mat, pos - Point3(0.0f, 0.0f, 14.0f), heading + 0xBB8);
    item::setupHalo(d, 5.0f);
    if ((unsigned char)d->entry->weaponKind < 2) {
        matTrans(&mat, 0.0f, 0.0f, 28.0f);
        matRot(&mat, 0, -0x4000);
    } else {
        matRot(&mat, 0, 0x4000);
    }
    modelDraw(model, tex, 3, pos, &mat, 0, -1, 0, 0);
}

// A rack with a weapon of about the value the level gives, or with arrows when none could be made.
WeaponRack::WeaponRack(Point3 pos, int h, char **tags) : GameObject(pos, 0, tags)
{
    heading = h;
    c28 = 40;
    flags |= 0x100001;
    float value = gameItemTreasureRamp();
    value *= (int)eRand() * 0.0000152587890625f * 0.1f + 0.95f;
    value *= (worldDifficulty * 0.2f + 0.8f) * 200.0f;
    if (findTagString("random", 0))
        value *= findTagFloat("random", 0);
    if (!item::createRandom(&weapon, (int)value, 0, -1, 1)) {
        item::create("arrows", &weapon, -1, 0);
        weapon.quantity = 40;
    }
}

// A glowing ball of ice: a blue light that follows it, and the casting sound.
IceBall::IceBall(Point3 pos, Point3 dir, Creature *owner, _vagHeader *v1, _vagHeader *v2, int n) : Projectile(pos, owner, 0),
      light(pos, 0, 100, 255, -32, 120.0f, 0.0f)
{
    velocity = dir;
    endFrame = frameNm + 600;
    damage = n;
    flags |= 1;
    objectAddToRunList(this);
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_cas_otiluk.anm"), this, 1.0f);
    hitSound = v2;
}

extern ParticleDef iceBallParticle1;
void objectRadialDamage(GameObject *source, Point3 pos, int maxDamage, float inner, float outer, int kind, int minDamage,
                        int flags);

// Flies on velocity a frame at a time, trailing three frost particles (the way of each is drawn twice, only the second counts). When it
// lands or hits something it bursts: an effect, a light, the hit sound, and radial damage around it (credited to its owner); it
// deletes itself at endFrame.
void IceBall::msg_run()
{
    float speed = 9.6f;
    if (move(velocity)) {
        addEffect(10, pos);
        endFrame = 0;
        new (blockAlloc(sizeof(LightEffect))) LightEffect(pos, 200.0f, 200.0f, 255.0f, -32.0f, 0.0f, 0.0f, 0.0f, 0.0f, 180.0f, 120.0f, 1.0f, 1.0f);
        char name[64];
        sprintf(name, "hit_iceball%d.anm", (eRand() & 3) + 1);
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), this, 1.0f);
        GameObject *owner = 0;
        if (this->owner.first)
            owner = (GameObject *)this->owner.first->object;
        if (owner && (owner->flags & 0x40))
            objectRadialDamage(this, pos, damage, 40.0f, 80.0f, 0x40500, 0x40, 0);
        else
            objectRadialDamage(this, pos, damage, 40.0f, 80.0f, 0x40500, 0, 0);
    }
    soundPan2D(voice, &pos, 1.0f);
    for (int i = 0; i < 3; i++) {
        Point3 v;
        inSphere(this, &v);
        v *= speed;
        inSphere(this, &v);
        v *= speed;
        P_AddParticle(&iceBallParticle1, &pos, &v, 0.0f);
    }
    *(Point3 *)&light.x = pos;
    lightUpdatePosition(&light);
    if (frameNm >= endFrame)
        delete this;
}

// A container made from code, with its own lump and resource names; bit 4 of `contents` makes it ready to be poked.
Container::Container(Point3 pos, short h, char *lump, char *name0, char *name1, char *name2, char *name3, int rad, int ht,
                     int contents, char **tags) : GameObject(pos, 0, tags)
{
    flags |= 0x10;
    fuseSound = -1;
    this->contents = contents;
    heading = h;
    textureName = name1;
    brokenModel = name2;
    brokenTexture = name3;
    lumpName = lump;
    modelName = name0;
    fuseLeft = 0;
    model = (_modelHeader *)lumpFindResource(lump, name0);
    texture = (_texture *)lumpFindResource(lumpName, textureName);
    radius = rad;
    height = ht;
    if (this->contents & 4)
        flags |= 0x100000;
    inWater = worldCheckForWater(world, this->pos, 12.0f, 0);
}

// A burst of sparks with an orange light, thrown by a spell.
Sparks::Sparks(Point3 pos, Point3 dir, Creature *owner, _vagHeader *v1, _vagHeader *v2, int a, int b, int c, int d)
    : Projectile(pos, owner, 0),
      light(pos, 318, 193, 0, -32, 120.0f, 0.0f)
{
    velocity = dir;
    endFrame = frameNm + 600;
    burstDamage = c;
    burstReach = d;
    damageMax = b;
    damageMin = a;
    objectAddToRunList(this);
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_ew_shockfire.anm"), this, 1.0f);
    hitSound = v2;
}

short P_StartTrail(int f406, int width, float seconds, int flags, int r, int g, int b, int a);
void P_ExtendTrail(int id, Point3 p);

// for the worldDirW and radius stores; ours stores `zero` directly, so the schedule differs.
LostSoul::LostSoul(Point3 pos, Point3 dir, int h, _vagHeader *v, int a, int b)
    : Projectile(pos, 0, 0),
      light(pos, 172, 252, 500, -32, 120.0f, 0.0f)
{
    radius = 0.0f;
    heading = h;
    velocity = dir;
    lit = b;
    straight = a;
    flags |= 0x4001;
    if (a == 1)
        this->endFrame = frameNm + 60;
    else
        endFrame = frameNm + 600;
    objectAddToRunList(this);
    trail = P_StartTrail(4, 750, 0.322f, 4, 107, 100, 234, 171);
    P_ExtendTrail(trail, this->pos);
    if (straight == 1 && lit == 0)
        lightDeactivate(&light);
}

OniBall::OniBall(Point3 pos, int, GameObject *owner, _vagHeader *) : Projectile(pos, 0, 0)
{
    radius = 0.0f;
    heading = eRand();
    flags |= 0x4000;
    endFrame = frameNm + 600;
    int roll = (int)eRand() % 0x10000;
    if (roll < 0x7333) {
        givesMana = 0;
        ((Creature *)owner)->timers[8] = 30;
    } else {
        givesMana = 1;
        ((Creature *)owner)->timers[10] = 30;
    }
    ((Creature *)owner)->glowFrame = frameNm;
    f58 = (int)(0.05f * ((Creature *)owner)->maxHitPoints);
    objectAddToRunList(this);
    this->pos.z += 36.0f;
    target.x = this->pos.x - 50.0f + (float)(int)(eRand() % 100);
    target.y = this->pos.y - 50.0f + (float)(int)(eRand() % 100);
    target.z = this->pos.z + (float)(int)(eRand() % 2000) + 36.0f;
}

// A spell's sparks hit an enemy of the caster once: a flash of light, a sound and an attack worth 0 with attribute 0x1F
// carrying the spell's two values.
void Sparks::msg_collision(GameObject *other)
{
    GameObject *owner = 0;
    if (this->owner.first)
        owner = (GameObject *)this->owner.first->object;
    if (endFrame && owner) {
        if (((Creature *)owner)->isEnemy(other)) {
            void *mem = blockAlloc(sizeof(LightEffect));
            if (mem)
                new (mem) LightEffect(pos, 255.0f, 200.0f, 100.0f, -32.0f, 0.0f, 0.0f, 0.0f, 0.0f, 180.0f, 120.0f, 1.0f, 1.0f);
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_ew_shockfire_hit.anm"), this, 1.0f);
            item::description desc;
            int va = damageMin;
            int vb = damageMax;
            setAttribute(&desc, 0x1F, 100, va, vb);
            gameAttackResolver(other, owner, 0.0f, 0.0f, 10000000, va, vb, 0xC060, &desc, false);
            endFrame = 0;
        }
    }
}

// Chains the platforms: the neighbours (box of 156 x 156 x 60) that are FallPlatforms not yet visited this frame and not triggered
// are picked at random until one of them finds a path; a platform with pathEnd set ends the chain.
int FallPlatform::findPath(int depth)
{
    pathDepth = depth;
    visitFrame = frameNm;
    if (pathEnd) {
        pathFrame = frameNm;
        return 1;
    }
    GameObject *list[16];
    Point3 lo(pos.x - 156.0f, pos.y - 156.0f, pos.z - 60.0f);
    Point3 hi(pos.x + 156.0f, pos.y + 156.0f, pos.z + 60.0f);
    objectFindInBox(lo, hi, list, 16);
    for (;;) {
        int n = 0;
        for (int i = 0; list[i]; i++) {
            FallPlatform *o = (FallPlatform *)list[i];
            if (o == this || typeid(*o) != typeid(FallPlatform))
                continue;
            if (o->visitFrame == frameNm || o->state)
                continue;
            list[n++] = list[i];
        }
        if (!n)
            return 0;
        int r = ((FallPlatform *)list[(int)eRand() % n])->findPath(pathDepth + 1);
        if (r) {
            pathFrame = frameNm;
            return r;
        }
    }
}

void worldSetDoorFlash(_worldHeader *w, int door, int on);

// A door platform's state (state): 0 waits until something stands on it (then starts the chain of neighbours via findPath and tells
// the ones off the path to trigger), 1 shakes (the door flashes on some frames) and plays a sound, 2 falls with an increasing
// speed, 3 waits 4 frames, 4 rises back in 60 frames on a hermite curve.
void FallPlatform::msg_run()
{
    switch ((ptrint)state) {
    case 0: {
        GameObject *found[0x40];
        Point3 lo, hi;
        worldFindDoorBoundingBox(world, door, &lo, &hi);
        lo.z = hi.z - 12.0f;
        hi.z += 6.0f;
        objectFindInBox(lo, hi, found, 0x40);
        int on = 0;
        for (int i = 0; found[i]; i++) {
            if (found[i]->flags & 1)
                continue;
            on = 1;
            break;
        }
        if (!on)
            break;
        if (startsPath) {
            findPath(0);
            static GameObject *list[32];
            Point3 lo(pos.x - 156.0f, pos.y - 156.0f, pos.z - 60.0f);
            Point3 hi(pos.x + 156.0f, pos.y + 156.0f, pos.z + 60.0f);
            objectFindInBox(lo, hi, list, 32);
            int last = 0;
            for (int i = 0; list[i]; i++) {
                FallPlatform *o = (FallPlatform *)list[i];
                if (o == this || typeid(*o) != typeid(FallPlatform))
                    continue;
                if (o->pathFrame == frameNm && last < o->pathDepth)
                    last = o->pathDepth;
            }
            for (int i = 0; list[i]; i++) {
                FallPlatform *o = (FallPlatform *)list[i];
                if (o == this || typeid(*o) != typeid(FallPlatform))
                    continue;
                if (o->pathFrame != frameNm || o->pathDepth < last)
                    o->msg_trigger(1);
            }
        }
        objectAddToRunList(this);
        state = (GameObject *)1;
        break;
    }
    case 1: {
        timer++;
        if (timer >= 4 && timer <= 6)
            worldSetDoorFlash(world, door, 1);
        if (timer >= 15 && timer <= 17)
            worldSetDoorFlash(world, door, 1);
        int wait = 34;
        if (startsPath)
            wait = 49;
        if (wait - shakeCut < timer) {
            timer = 0;
            state = (GameObject *)2;
            char name[0x40];
            sprintf(name, "game_platform_fall%d.anm", eRand() % 3 + 1);
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), this, 1.0f);
        }
        break;
    }
    case 2: {
        fallSpeed += 8.9999991f;
        fallen += fallSpeed * 0.016666666f;
        Point3 p(0.0f, 0.0f, -fallen);
        worldMoveDoor(world, door, p, 0);
        worldSetDoorHeight(world, door, (float)(int)((float)doorHeight - fallen));
        if (fallen > 720.0f) {
            timer = 0;
            state = (GameObject *)3;
            objectAddToSlowRunList(this);
        }
        break;
    }
    case 3:
        if (timer++ >= 4) {
            state = (GameObject *)4;
            objectAddToRunList(this);
            timer = -(eRand() & 0x1F);
        }
        break;
    case 4: {
        timer++;
        if (timer >= 0) {
            float t = (float)(60 - timer) * 0.016666666f;
            if (t < 0.0f) {
                t = 0.0f;
                worldSetDoorHeight(world, door, (float)doorHeight);
                objectAddToMediumRunList(this);
                timer = 0;
                fallSpeed = t;
                fallen = t;
                state = 0;
            }
            Point3 p(0.0f, 0.0f, evalHermite(t, 0.0f, 1.0f, 0.0f, 2.0f) * -360.0f);
            worldMoveDoor(world, door, p, (short)(int)(p.z * 153.0f));
        }
        break;
    }
    }
}

void lightUpdatePosition(Light *l);

// Burns whoever walks through it (every twelfth frame), except its owner and, when the owner is a player, other players.
void FireTrail::msg_collision(GameObject *other)
{
    if (!other)
        return;
    if (this->owner.first) {
        GameObject *owner = (GameObject *)this->owner.first->object;
        if (owner == other)
            return;
        if ((owner->flags & 0x40) && (other->flags & 0x40))
            return;
    }
    if (frameNm % 12 != 0)
        return;
    bool byPlayer = false;
    if (this->owner.first && (((GameObject *)this->owner.first->object)->flags & 0x40))
        byPlayer = true;
    item::description desc;
    setAttribute(&desc, 0x15, byPlayer ? 1 : 3, byPlayer ? 1 : 3, 0);
    gameAttackResolver(other, this->owner.first ? (GameObject *)this->owner.first->object : 0, 0.0f, 0.0f, 100000, 0, 0, 0x100C040, &desc, false);
}

extern ParticleDef fireTrailParticle, trackfireTrailParticle;

static inline Point3 times(const Point3 &a, float s) { return Point3(a.x * s, a.y * s, a.z * s); }

// Four sparks a frame, each from a random place between its two ends, weaker as its last frame comes near; then it deletes itself.
void FireTrail::msg_run()
{
    int left = endFrame - frameNm;
    float fade = (float)left * 0.03f;
    if (fade > 1.0f)
        fade = 1.0f;
    for (int i = 0; i < 4; i++) {
        float t = (float)(int)eRand() * 0.0000152587890625f;
        float s = 1.0f - t;
        Point3 p(pos.x * t + otherEnd.x * s, pos.y * t + otherEnd.y * s, pos.z * t + otherEnd.z * s);
        Point3 v;
        v = times(randomPoint(this), 2.4f);
        v.z += 7.5f;
        v *= fade;
        P_AddParticle(*(signed char *)&kind ? &trackfireTrailParticle : &fireTrailParticle, &p, &v, 0.0f);
    }
    if (left <= 0)
        delete this;
}

extern int levelFlags;
void hudGivePlayerGold(int player, Point3 at, int amount);

// Throws item `d` out of the chest as a prop, at a random heading around the chest's.
static inline void chestThrowItem(Chest *c, item::description *d)
{
    PhProp *p = new (blockAlloc(sizeof(PhProp))) PhProp(c->pos + Point3(0.0f, 0.0f, 12.0f), "equipmnt.lmp", item::globalItem[item::getProxyMeshId(d)].name0,
                       item::globalItem[item::getProxyMeshId(d)].name1, 1, 0x441, d, 1.0f);
    if (p) {
        int a = ((int)c->eRand() & 0x3FFF) - 0x2000;
        Point3 v(icos(c->heading + a), isin(c->heading + a), 0.0f);
        p->speed.x = v.x * 24.0f;
        p->speed.y = v.y * 24.0f;
        p->initStuff(0x441);
    }
}

// The first poke opens the chest (sound, animation, joins the run list) and throws its contents out: the items it names, a number of
// potions, and random treasure; the next ones take its gold.
void Chest::msg_poke(int who)
{
    if (opened == 0) {
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "door_wdchst_open.anm"), this, 1.0f);
        animAdd(&anim, (AnimationHeader *)resources[3].anim, 0x204);
        opened = 1;
        objectAddToRunList(this);
        openFrame = frameNm;
        if (gold <= 0)
            flags &= 0xFFEFFFFF;
        for (int i = 0; findTagString("item", i); i++) {
            item::description d;
            item::create(findTagString("item", i), &d, -1, 0);
            chestThrowItem(this, &d);
        }
        for (int i = 0; i < findTagInt("potions", 0); i++) {
            item::description d;
            item::makeRandomPotion(&d);
            chestThrowItem(this, &d);
        }
        for (int i = 0; findTagString("random", i); i++) {
            item::description d;
            float value = findTagFloat("random", i) * gameItemTreasureRamp();
            value *= ((float)(int)eRand() * 0.0000152587890625f * 0.1f + 0.95f) * 600.0f;
            if (levelFlags & 0x10000)
                value += value;
            if (levelFlags & 0x8000)
                value += value;
            static int catagry[] = {0, 1, 2};
            if (item::createRandom(&d, (int)value, catagry[eRand() % 3], -1, 1))
                chestThrowItem(this, &d);
        }
        return;
    }
    parts = 1;
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "game_pu_coin.anm"), this, 1.0f);
    hudGivePlayerGold(who, pos, gold);
    gold = 0;
}

extern ParticleDef rootParticle;
void P_ExtendTrail(int id, Point3 p);

// A random place in a cube of this size around zero.
static inline Point3 spread(GameObject *o, float size)
{
    float x = ((float)(int)o->eRand() * 0.0000152587890625f - 0.5f) * size;
    float y = ((float)(int)o->eRand() * 0.0000152587890625f - 0.5f) * size;
    float z = ((float)(int)o->eRand() * 0.0000152587890625f - 0.5f) * size;
    return Point3(x, y, z);
}

// The root turns and drags itself around its target (target): it follows the target at 20 units, sprinkles leaf particles from the
// target's shadow points, and dies at its end frame.
void Root::msg_run()
{
    heading += 0x1FF;
    f5C = Point3(icos(heading) * 108.343f, isin(heading) * 108.343f, 28.217f);
    f5C.z = (float)fBC * 0.937f;
    Point3 side(f5C.y, -f5C.x, 0.0f);
    side *= 1.0f / sqrtf(lengthSq(side));
    GameObject *t = target;
    pos.x = t->pos.x + icos(frameNm << 11) * 20.0f;
    pos.y = t->pos.y + isin(frameNm << 11) * 20.0f;
    pos.z += f5C.z;
    if ((float)(frameNm - startFrame) < 90.0f)
        P_ExtendTrail(trail, pos);
    static ResourceMap leafVif("fx.lmp", "leafclump.vif");
    static ResourceMap leafTex("fx.lmp", "leafclump.tex");
    _modelHeader *model = t->getModel();
    int n = modelGetNmShadowPoints(model);
    if (n) {
        float life = 0.0f;
        for (int i = 0; i < n; i++) {
            Point3 sp;
            float spin;
            modelGetShadowPos(model, &((Creature *)t)->animation, t->pos, t->heading, i, &sp, &spin, 0, 1.0f);
            if ((int)eRand() % 0x10000 < 0x17A && sp.z < (float)(frameNm - startFrame) * 1.5f) {
                Point3 at = t->pos + Point3(0.0f, 0.0f, 36.0f);
                sp.x += (sp.x - at.x) * 0.239f;
                sp.y += (sp.y - at.y) * 0.239f;
                sp.z += (sp.z - at.z) * 0.239f;
                sp += spread(this, 8.166f);
                sp.z += 11.269f;
                Point3 still(0.0f, 0.0f, 0.0f);
                P_AddParticle(&rootParticle, &sp, &still, life);
            }
        }
    }
    if (frameNm >= endFrame)
        delete this;
}
