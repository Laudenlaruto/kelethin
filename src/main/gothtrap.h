// GothTrap (main/GothTrap): props that switch something on while the player is near.
#ifndef GOTHTRAP_H
#define GOTHTRAP_H

#ifdef TYPEINFO_UNIT             // typeinfo1.cpp and the like: see there
#pragma interface
#endif

#include "autoprop.h"
#include "creature.h"  // FxCreatureState
#include "vec.h"

void objectAlwaysDraw(GameObject *obj);
void objectCancelAllAlwaysDraw();

class HackDoor : public AutoProp {
public:
    HackDoor(char *name, Point3 pos, short heading, char **res);
#if !defined(GOTHTRAP_CPP) || defined(FAYDARK_PC)            // gothtrap.cpp: without a virtual function of its own the class has its destructor and type_info there
    void setPassableState(bool passable);
#endif
};

class EggSack : public AutoPropLP {
public:
    EggSack(char *name, Point3 pos, short heading, char **res);
};

class GothTrap : public AutoProp {
public:
    int f198;                   // 0x198: nothing uses it (createByName makes room for it)
    GothTrap(char *name, Point3 pos, short heading, char **res);
    void setPassableState(bool passable);
    void msg_run();
};

class AntTrap : public AutoProp {
public:
    AnimationHeader *trapAnim;  // 0x198: anttrapa.anm
    AntTrap(char *name, Point3 pos, short heading, char **res);
#if defined(ANTTRAP_RUN) && !defined(FAYDARK_PC)              // anttraprun.cpp: keeps the destructor and the type_info in their own files
    ~AntTrap();
#endif
    void msg_run();
};

class HateHole : public AutoProp {
public:
    float floorHeight;          // 0x198: the height of its door
    HateHole(char *name, Point3 pos, short heading, char **res);
    void setPassableState(bool passable);
    void msg_run();
};

class HateBridge : public AutoProp {
public:
    int f198;                   // 0x198: nothing uses it (createByName makes room for it)
    HateBridge(char *name, Point3 pos, short heading, char **res);
    void msg_run();
    void setPassableState(bool passable);
};

class HateGate : public AutoProp {
public:
    FxCreatureState fx;         // 0x198
    HateGate(char *name, Point3 pos, short heading, char **res);
    void msg_run();
};

class HateInto : public AutoProp {
public:
    FxCreatureState fx;         // 0x198
    HateInto(char *name, Point3 pos, short heading, char **res);
    void msg_run();
};

#endif
