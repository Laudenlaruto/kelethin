// Catapult (main/Catapult).
#include "creature.h"

class FireBomblet;
#include "catapult.h"
extern signed char cutMode;

// In a cutscene the shot goes with it; the objects in its list always do.
Catapult::~Catapult()
{
    for (ListNode *n = targets.first; n != 0;) {
        ListNode *next = n->next;
        if (n->object) {
            delete (GameObject *)n->object;
            n->object = 0;
        }
        n = next;
    }
    if (shot != 0 && cutMode != 0)
        delete shot;
}
// One byte: whether the animation is playing.
int Catapult::msg_save(char *buf)
{
    char *p = buf;
    *buf = animState()->count > 0;
    buf++;
    return buf - p;
}

// Starts the animation again when it was playing.
int Catapult::msg_load(char *buf)
{
    char *p = buf;
    buf++;
    if (buf[-1]) {
        animInitState(animState());
        animAdd(animState(), (AnimationHeader *)lumpFindResource("catapult.lmp", "catapult.anm"), 1);
    }
    return buf - p;
}

// Restarts the animation.
void Catapult::msg_trigger(int id)
{
    animInitState(animState());
    animAdd(animState(), (AnimationHeader *)lumpFindResource("catapult.lmp", "catapult.anm"), 1);
}

#include "world.h"
#include "vec.h"
void modelResetOptionalParams();
void modelSetShadowScale(float scale);
void matMakeTransYaw(Matrix34 *m, Point3 pos, short yaw);

inline void normalize(Point3 &v) { v *= 1.0f / sqrtf(dot(v, v)); }

// Draws the catapult, with its shadow while it is well in front of the camera.
void Catapult::msg_draw()
{
    if (hidden || disabled)
        return;
    _drawRecord *record = 0;
    Matrix34 mat;
    Point3 front(worldViewMatrix.m[2], worldViewMatrix.m[6], worldViewMatrix.m[10]);
    Point3 way = pos - worldCameraPos;
    normalize(front);
    modelSetShadowScale(2.917964f);
    matMakeTransYaw(&mat, pos, heading + 0x4000);
    if (dot(way, front) < -244.0f)
        record = modelDrawShadow((_modelHeader *)resources[1].anim, 1, &mat, animState(), 0);
    if (animating)
        modelDraw((_modelHeader *)resources[1].anim, (_texture *)resources[2].anim, 0, pos, &mat, animState(), -1, record, 0);
    else
        modelDraw((_modelHeader *)resources[1].anim, (_texture *)resources[2].anim, 0, pos, &mat, 0, -1, record, 0);
    modelResetOptionalParams();
}

#include "gameobject.h"
void modelGetCharAttachmentPos(_modelHeader *m, Point3 at, short heading, AnimationState *anim, int n, Point3 *pos, Point3 *dir,
                               float scale);

// Fires a held bomblet once the animation reaches the release point, and keeps it in the arm until then.
void Catapult::msg_run()
{
    if (disabled)
        return;
    active = objectActiveProcessing(this, active, 0x640);
    if (!active)
        return;
    if (delay) {
        delay--;
        return;
    }
    float t = anim.slots[0].position;
    if (!fired && !loaded) {
        if (t < 2.100179911f) {
            fired = 1;
            if (script && !scriptStart(script)) {
                animating = 0;
            } else {
                Point3 vel;
                vel.x = icos(heading);
                vel.y = isin(heading);
                vel.z = 0.5f;
                vel.z = speed * vel.z;
                vel.y *= speed;
                vel.x *= speed;
                FireBomblet *b = new (blockAlloc(sizeof(FireBomblet)))
                    FireBomblet(pos, heading - 0x8000, 0, pos + Point3(0.0f, 0.0f, 100.0f), &vel, 1);
                shot = b;
                if (b)
                    b->setHold(1);
                animating = 1;
                loaded = 1;
            }
        }
    } else if (t > 158.5796814f) {
        if (loaded) {
            if (shot)
                ((FireBomblet *)shot)->setHold(0);
            shot = 0;
            loaded = 0;
        }
        fired = 0;
    }
    if (anim.count)
        animAdvanceAnimation(animState(), &pos, 0, 0);
    if (shot)
        modelGetCharAttachmentPos((_modelHeader *)resources[1].anim, pos, heading, animState(), 0, &((FireBomblet *)shot)->pos,
                                  &attach, 1.0f);
}

void objectAddToRunList(GameObject *o);

// The way from `a` to `b`.
inline void between(Point3 *way, const Point3 &a, const Point3 &b)
{
    way->x = b.x - a.x;
    way->y = b.y - a.y;
    way->z = b.z - a.z;
}

struct CatapultBroken {
    char pad00[0x12];
    signed char pieces;         // 0x12
};

// Destroyed: scatters its pieces as props (some burning), lets the held bomblet fly at the attacker, runs its death script.
void Catapult::msg_hurt(float damage, GameObject *from, int kind)
{
    if (disabled)
        return;
    disabled = 1;
    if (!active)
        objectAddToRunList(this);
    int reduce = 0;
    if (findTagString("reduceCarnage", 0))
        reduce = findTagInt("reduceCarnage", 0) != 0;
    CatapultBroken *broken = (CatapultBroken *)lumpFindResource("catapult.lmp", "catapult_broken.vif");
    for (int i = 0; i < broken->pieces; i++) {
        if (!reduce || (unsigned short)(eRand() & 1)) {
            PhProp *prop = new (blockAlloc(sizeof(PhProp)))
                PhProp(pos, "catapult.lmp", "catapult_broken.vif", "catapult_broken.tex", 1 << i, 0x216, 0, 1.0f);
            if (prop && !(eRand() & 7))
                prop->setOnFire(1);
        }
    }
    if (loaded && shot && !cutMode) {
        ((FireBomblet *)shot)->setHold(0);
        ((FireBomblet *)shot)->detach();
        Point3 &way = ((FireBomblet *)shot)->velocity;
        shot = 0;
        between(&way, from->pos, pos);
        normalize(way);
        way *= 4.0f;
        loaded = 0;
    }
    char *death = findTagString("deathScript", 0);
    if (death)
        scriptStart(death);
    objectAddToDeleteList(this);
}

void objectAddToRunList(GameObject *o);
extern GameObject::resourceMap catapultResourceMap[];
#include "list.h"

// Sets up the animation, the launch speed, and a ring of blockers around the catapult unless hidden.
Catapult::Catapult(Point3 pos, short heading, char **tags) : GameObject(pos, catapultResourceMap, tags)
{
    c28 = 0x48;
    this->heading = heading;
    radius = 0;
    flags = 0;
    shot = 0;
    animating = 0;
    fired = 0;
    loaded = 0;
    if (findTagString("launchvel", 0))
        speed = findTagInt("launchvel", 0) * 0.0166666657f;
    else
        speed = 5.516665936f;
    if (findTagString("stagger", 0))
        delay = findTagInt("stagger", 0) * 60;
    else
        delay = 0;
    script = findTagString("script", 0);
    if (findTagString("hide", 0))
        hidden = findTagInt("hide", 0);
    else
        hidden = 0;
    objectAddToRunList(this);
    animInitState(animState());
    disabled = 0;
    if (findTagInt("cutHold", 0))
        delay = 0;
    else
        animAdd(animState(), (AnimationHeader *)lumpFindResource("catapult.lmp", "catapult.anm"), 1);
    if (!hidden) {
        float r = 30.0f;
        float space = 22.5f;
        Point3 fwd(icos(this->heading), isin(this->heading), 0.0f);
        Point3 side(icos(this->heading + 0x4000), isin(this->heading + 0x4000), 0.0f);
        for (int i = -3; i < 5; i++) {
            for (int j = -1; j < 2; j++) {
                if ((unsigned)(i + 2) >= 6 || j != 0) {
                    Blocker *b = new (blockAlloc(sizeof(Blocker))) Blocker(this->pos, this->heading, 0);
                    if (b) {
                        float a = i * space;
                        float c = j * space;
                        b->flags |= 0x4000;
                        b->pos.x += fwd.x * a + side.x * c;
                        b->pos.y += fwd.y * a + side.y * c;
                        if (i < 0)
                            b->radius = r + 8.0f;
                        else
                            b->radius = r;
                        listOnewayLink(&targets,LINKS(b), b);
                    }
                }
            }
        }
    }
}
