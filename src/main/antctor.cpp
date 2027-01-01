// Ant's constructor (main/Ant), on its own.
#include "../ptrint.h"
#include "monsters.h"
#include "gameobject.h"

extern GameObject::resourceMap antResourceMap[];
extern GameObject::resourceMap santResourceMap[];
int strticmp(const char *a, const char *b);
void objectAddToSlowRunList(GameObject *o);

// Color and type come from the tags or the name; the speed scale of the plain ones is a random 0.75 to 1.0.
Ant::Ant(Point3 pos, short h, char **tags, char *name, char type)
    : Creature(pos, h, type == 0 ? antResourceMap : santResourceMap, (float)(int)(eRand() % 14 + 4), tags)
{
    c28 = 0x14;
    moveSpeed = 140.0f;
    turnSpeed = 1.2f;
    radius = 18.0f;
    createdFrame = frameNm;
    flags64 |= 0x8000001000LL;
    species = 0x12;
    damageTaken = 0.0f;
    active = 0;
    state = 0;
    f3CC = 0;
    f3D4 = 0;
    variant = eRand() & 1;
    variant = findTagInt("Color", 0);
    kind = findTagInt("Type", 0);
    if (!strticmp(name, "antblack")) {
        variant = 1;
    } else if (!strticmp(name, "antdroneblack")) {
        variant = 1;
        kind = 1;
    } else if (!strticmp(name, "antdrone")) {
        variant = 0;
        kind = 1;
    } else if (!strticmp(name, "antblocker")) {
        variant = 0;
        kind = 2;
    }
    chunkSet = 0;
    if (type == 1) {
        speedScale = 1.47f;
        radius = 20.0f;
        variant = 0;
        if ((unsigned short)(eRand() & 1))
            chunkSet |= 1;
        setParameters(3.0f, 1.5f, 1.5f, 1.0f, 1.0f, 1);
        if (kind == 2) {
            radius = 25.0f;
            speedScale = 1.6f;
        }
    } else {
        if (variant == 0) {
            if (kind == 1) {
                chunkSet = 1;
                speedScale = 1.1f;
                setParameters(1.5f, 1.4f, 0.7f, 1.0f, 1.0f, 1);
            } else {
                speedScale = (float)((double)((float)(int)(eRand() % 6) * 0.05f) + 0.75);
                setParameters(1.3f, 1.2f, 0.5f, 1.0f, 1.0f, 1);
            }
            resist[0] = 0.2f;
        } else {
            if (kind == 1) {
                chunkSet = 1;
                speedScale = 1.1f;
                setParameters(1.5f, 1.4f, 0.7f, 1.0f, 1.0f, 1);
            } else {
                speedScale = (float)((double)((float)(int)(eRand() % 6) * 0.05f) + 0.75);
                setParameters(1.4f, 1.2f, 0.5f, 1.0f, 1.0f, 1);
            }
            resist[0] = 0.3f;
        }
    }
    fD0 = 0;
    glowType = 0;
    if (kind == 0 && (int)eRand() * 0.0000152587890625f < 0.15f)
        fD0 = (GameObject *)(ptrint)((eRand() & 1) + 1);
    switch ((ptrint)fD0) {
    case 1:
        glowType = 2;
        break;
    case 2:
        glowType = 4;
        break;
    }
    radius = radius * speedScale;
    activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, chunkSet);
    animInitState(&animation);
    animAdd(&animation, (AnimationHeader *)resources[10].anim, 1);
    objectAddToSlowRunList(this);
    setAnimEventFlags(4, 0.3f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(5, 0.7f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0xE, 0.3f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(6, 0.5f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(7, 0.5f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(8, 0.5f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    finishConstruction();
}
