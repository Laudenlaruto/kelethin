// AutoProp's constructor, AutoProp::setState and AutoProp::msg_run (main/AutoProp), on their own.
#include "autoprop.h"
#include "objectlists.h"
#include "net.h"
#include "vec.h"

extern "C" int sprintf(char *, const char *, ...);
extern "C" char *strcat(char *, const char *);
extern "C" int strcasecmp(const char *, const char *);
int strticmp(const char *a, const char *b);
float gameDifficultyScale();
void animRandomizeTime(AnimationState *a);
int worldFindClosestDoor(_worldHeader *w, Point3 pos);
void worldSetDoorCollision(_worldHeader *w, int door, int on);
int worldGetDoorHeight(_worldHeader *w, int door);
void objectAddToSlowRunList(GameObject *o);

// The first marks of an animation, which lie in its header: at `time` it reaches the mark `kind`.
struct AnimMarks {
    char pad[0x14];
    struct {
        float time;
        char kind;
    } mark[4];
};

// How far apart two places are in the plane.
static inline float flatDistance(const Point3 &a, const Point3 &b)
{
    float x = a.x - b.x;
    float y = a.y - b.y;
    return sqrtf(x * x + y * y);
}

// The tags choose behaviour flags (f11C), the animation per state ("States" count, or one "<model>.anm"), the "Passable"
// string of 0/1 flags, and whether it is a door (blocks a world door) or a switch.
AutoProp::AutoProp(char *name, Point3 pos, short heading, char **res) : AutoObject(name, pos, heading, res)
{
    doorId = -1;
    state = 0;
    stateChunks = 0;
    if (findTagInt("Breakable", 0))
        f11C |= 4;
    if (findTagInt("Crumble", 0))
        f11C |= 8;
    if (findTagInt("Pokeable", 0)) {
        flags |= 0x100000;
        f11C |= 0x10;
    }
    if (findTagInt("NoMessage", 0))
        f11C |= 0x20;
    if (findTagInt("Triggerable", 0))
        f11C |= 0x40;
    if (findTagInt("LoopingState", 0))
        f11C |= 0x80;
    if (findTagInt("RemoveChunks", 0))
        f11C |= 0x100;
    nmStates = findTagInt("States", 0);
    if (nmStates) {
        char buf[32];
        for (int i = 0; i <= nmStates; i++) {
            sprintf(buf, "%s%d.anm", modelName, i);
            steps[i].anim = (AnimationHeader *)lumpFindResource(lumpName, buf);
        }
    } else {
        char buf2[32];
        sprintf(buf2, "%s.anm", modelName);
        steps[0].anim = (AnimationHeader *)lumpFindResource(lumpName, buf2);
    }
    char *passable = findTagString("Passable", 0);
    if (passable) {
        char *p = passable;
        for (int i = 0; i < 10 && *p; i++, p++)
            steps[i].flags |= (*p == '1');
    }
    if (findTagInt("AutoDoor", 0)) {
        f11C |= 1;
        findTagInt("DoubleSided", 0);
        doorId = worldFindClosestDoor(world, this->pos);
        worldSetDoorCollision(world, doorId, 1);
        doorHeight = (float)worldGetDoorHeight(world, doorId);
        if (nmStates == 0) {
            nmStates = 2;
            steps[1].anim = steps[0].anim;
            steps[1].flags = 1;
            steps[0].anim = 0;
        }
        if (steps[0].anim) {
            animAdd(&anim, steps[0].anim, 6);
            animSetToEnd(&anim);
        }
    } else if (findTagInt("AutoSwitch", 0)) {
        f11C |= 2;
        if (nmStates == 0) {
            nmStates = 2;
            steps[1].anim = steps[0].anim;
            steps[0].anim = 0;
        }
        if (steps[0].anim) {
            animAdd(&anim, steps[0].anim, 6);
            animSetToEnd(&anim);
        }
    } else if (steps[0].anim) {
        animAdd(&anim, steps[0].anim, 1);
        animRandomizeTime(&anim);
    }
    strcpy(vifName, modelName);
    strcat(vifName, ".vif");
    strcpy(texName, modelName);
    strcat(texName, ".tex");
    chunks = modelGetActiveChunks(model, stateChunks);
    setPassableState(steps[0].flags & 1);
    if (findTagInt("StartState", 0))
        setState(findTagInt("StartState", 0));
    objectAddToSlowRunList(this);
    if (!strcasecmp(modelName, "pipepistona")) {
        if (steps[0].anim) {
            ((AnimMarks *)steps[0].anim)->mark[0].time = 0.25f;
            ((AnimMarks *)steps[0].anim)->mark[0].kind = 1;
            ((AnimMarks *)steps[0].anim)->mark[1].time = 1.0f;
            ((AnimMarks *)steps[0].anim)->mark[1].kind = 2;
            ((AnimMarks *)steps[0].anim)->mark[2].time = 1.85f;
            ((AnimMarks *)steps[0].anim)->mark[2].kind = 1;
            ((AnimMarks *)steps[0].anim)->mark[3].time = 2.6f;
            ((AnimMarks *)steps[0].anim)->mark[3].kind = 2;
        }
    } else if (!strcasecmp(modelName, "laundry")) {
        c28 = 168;
    }
    hurting = 0;
}

// Puts the prop in state s: the chunks of the model up to s are active, the state's animation plays to
// its end, and the passable state follows the state's flag 1.
void AutoProp::setState(int s)
{
    if (s < nmStates) {
        state = s;
        f17C = 0;
        stateChunks = 0;
        if (state)
            for (int i = 0; i < state + 1; i++)
                stateChunks |= 1 << i;
        chunks = modelGetActiveChunks(model, stateChunks);
        anim.count = 0;
        if (steps[state].anim) {
            animAdd(&anim, steps[state].anim, steps[state].flags & 2 ? 3 : 6);
            animSetToEnd(&anim);
        }
        setPassableState(steps[state].flags & 1);
    }
}

// Once awake, it moves its animation on and counts frames. The prop with this name (a piston that shoots out of the wall)
// hurts the players in front of it while its animation says so, and shoves them to the side.
void AutoProp::msg_run()
{
    f118 = objectActiveProcessing(this, f118, (unsigned char)c28 + 0x1E0) != 0;
    if (!f118)
        return;
    if (anim.count)
        fC0 = animAdvanceAnimation(&anim, &pos, 0, 0);
    else
        fC0 = 0;
    f17C++;
    if (strticmp(modelName, "pipepistona") != 0)
        return;
    Point3 at = pos;
    Point3 off(icos(heading) * 48.0f, isin(heading) * 48.0f, 24.0f);
    at += off;
    if (fC0 & 1)
        hurting = 1;
    else if (fC0 & 2)
        hurting = 0;
    if (!hurting)
        return;
    for (int i = 0; i < nmPlayers; i++) {
        if (player[i].creature && !(player[i].creature->flags & 8)) {
            if (flatDistance(at, player[i].creature->pos) < 18.0f) {
                float damage = gameDifficultyScale() * 0.3f;
                gameAttackResolver(player[i].creature, this, damage, damage, 10000, 0, 0, 0x41, 0, false);
                player[i].creature->slideSpeed = 100.0f;
                int a = iatan2(player[i].creature->pos.y - at.y, player[i].creature->pos.x - at.x);
                if ((short)(a - heading) < 0)
                    player[i].creature->hurtDir = heading - 0x4000;
                else
                    player[i].creature->hurtDir = heading + 0x4000;
            }
        }
    }
}
