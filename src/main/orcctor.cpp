// Orc's constructor (main/Orc), on its own.
#include "../ptrint.h"
#include "monsters.h"
#include "list.h"

extern GameObject::resourceMap orc1ResourceMap[], orc2ResourceMap[], orc1WeaponResourceMap[], orc2WeaponResourceMap[];
extern char D_004718E8[], D_004718F8[], D_00471908[], D_00471918[], D_00471928[], D_00471938[];
extern char D_00471948[], D_00471958[], D_00471968[], D_00471978[], D_00471988[], D_00471998[];
int strticmp(const char *a, const char *b);
void objectAddToSlowRunList(GameObject *o);

// The orc's kind (f45C) is random or named, and each kind gets its armour flags (fF4 is chunkSet),
// an optional variant in fD0 and a stance in f458; then its weapon, its type, its animation and its event flags.
Orc::Orc(Point3 at, short h, char **tags, char *kind, char variant)
    : Creature(at, h, variant == 0 ? orc1ResourceMap : orc2ResourceMap, (float)(int)(eRand() % 14 + 4), tags)
{
#ifdef FAYDARK_PC
    list468.first = 0;
#else
    *(int *)((char *)this + 0x468) = 0;
#endif
    if (variant == 0) {
        if ((ptrint)orc1WeaponResourceMap[0].anim != resourceFrame) {
            for (int i = 1; orc1WeaponResourceMap[i].id; i++)
                orc1WeaponResourceMap[i].anim = (AnimData *)lumpFindResource((char *)orc1WeaponResourceMap[0].id, (char *)orc1WeaponResourceMap[i].id);
            orc1WeaponResourceMap[0].anim = (AnimData *)(ptrint)resourceFrame;
        }
        gear = orc1WeaponResourceMap;
    }
    if (variant == 1) {
        if ((ptrint)orc2WeaponResourceMap[0].anim != resourceFrame) {
            for (int i = 1; orc2WeaponResourceMap[i].id; i++)
                orc2WeaponResourceMap[i].anim = (AnimData *)lumpFindResource((char *)orc2WeaponResourceMap[0].id, (char *)orc2WeaponResourceMap[i].id);
            orc2WeaponResourceMap[0].anim = (AnimData *)(ptrint)resourceFrame;
        }
        gear = orc2WeaponResourceMap;
    }
    c28 = 0x28;
    moveSpeed = 80.0f;
    turnSpeed = 1.2f;
    radius = 18.0f;
    createdFrame = frameNm;
    flags64 |= 0x40400LL;
    active = 0;
    state = 0;
#ifdef FAYDARK_PC
    f460 = 0;
#else
    *(int *)((char *)this + 0x460) = 0;
#endif
    f45C = (unsigned short)(eRand() % 6);
    if (f45C == 3)
        f45C = 0;
    if (!strticmp(kind, D_004718E8))
        f45C = 0;
    else if (!strticmp(kind, D_004718F8))
        f45C = 1;
    else if (!strticmp(kind, D_00471908))
        f45C = 3;
    else if (!strticmp(kind, D_00471918))
        f45C = 2;
    else if (!strticmp(kind, D_00471928))
        f45C = 4;
    else if (!strticmp(kind, D_00471938))
        f45C = 5;
    else if (!strticmp(kind, D_00471948))
        f45C = 0;
    else if (!strticmp(kind, D_00471958))
        f45C = 1;
    else if (!strticmp(kind, D_00471968))
        f45C = 3;
    else if (!strticmp(kind, D_00471978))
        f45C = 2;
    else if (!strticmp(kind, D_00471988))
        f45C = 4;
    else if (!strticmp(kind, D_00471998))
        f45C = 5;
    chunkSet = 0;
    f3CC = 0;
    unsigned r = eRand();
    int type = f45C;
    if (type == 0 || type == 4) {
        if (r & 1) {
            if (r & 2)
                chunkSet |= 1;
            else
                chunkSet |= 2;
        } else if (r & 2) {
            chunkSet |= 0x100;
        } else if (r & 4) {
            chunkSet |= 0x200;
        } else {
            chunkSet |= 0x400;
        }
        if (type == 4) {
            if ((float)(int)eRand() * (1.0f / 65536.0f) < 0.1f)
                *(int *)&fD0 = eRand() % 3 + 1;
            f464 = 1;
        } else if (r & 0x32) {
            if ((unsigned short)(eRand() & 1) == 0)
                f458 = 8;
        }
    } else if (type == 1) {
        if ((float)(int)eRand() * (1.0f / 65536.0f) < 0.1f)
            *(int *)&fD0 = (eRand() & 1) + 1;
        chunkSet |= 0x400000;
        if (r & 1)
            chunkSet |= 0x800000;
        if (r & 2)
            chunkSet |= 0x200000;
        chunkSet |= 0x2000;
        if (r & 4)
            chunkSet |= 0x10;
        else if (r & 8)
            chunkSet |= 8;
        else
            chunkSet |= 4;
        chunkSet |= 0x2000;
        chunkSet |= 1 << ((eRand() & 3) + 0xF);
        if (r & 0x16C)
            f458 = (eRand() & 1) + 9;
    } else if (type == 2 || type == 3) {
        chunkSet |= 1 << ((eRand() & 1) + 5);
        if ((chunkSet & 0x20) && (r & 1))
            chunkSet |= 0x1000;
        chunkSet |= 0xE04000;
        chunkSet |= 1 << ((eRand() & 1) + 0x13);
        f458 = (eRand() & 1) + 0xB;
        if (f45C == 3) {
            if ((float)(int)eRand() * (1.0f / 65536.0f) < 0.1f)
                *(int *)&fD0 = (eRand() & 3) + 1;
        } else {
            if ((float)(int)eRand() * (1.0f / 65536.0f) < 0.1f)
                *(int *)&fD0 = (eRand() & 3) + 1;
        }
    } else if (type == 5) {
        chunkSet |= 0x20000000;
    }
    setWeapon();
    initType(0);
    activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, chunkSet);
    animInitState(&animation);
    animAdd(&animation, (AnimationHeader *)resources[eRand() % 3 * 2 + 31].anim, 1);
    objectAddToSlowRunList(this);
    setAnimEventFlags(0x13, 0.3f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x14, 0.3f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x15, 0.3f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x16, 1.0f, 1, 2.0f, 2, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x17, 0.3f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x18, 0.3f, 2, 0.6f, 1, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x19, 0.2f, 2, 0.5f, 2, 1.0f, 1, 0.0f, 0);
    setAnimEventFlags(0x1A, 0.2f, 2, 0.5f, 2, 1.0f, 1, 0.0f, 0);
    setAnimEventFlags(3, 3.0f, 1, 1.5f, 2, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(4, 1.0f, 1, 1.5f, 2, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(5, 1.0f, 1, 1.5f, 2, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(6, 0.4f, 1, 1.5f, 2, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(7, 1.0f, 1, 1.5f, 2, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(8, 1.0f, 1, 1.5f, 2, 0.0f, 0, 0.0f, 0);
    finishConstruction();
}
