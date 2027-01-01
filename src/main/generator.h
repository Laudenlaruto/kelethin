// Generator (main/Generator): spawns creatures when triggered.
#ifndef GENERATOR_H
#define GENERATOR_H

#ifdef TYPEINFO_UNIT             // typeinfo1.cpp and the like: see there
#pragma interface
#endif

#include "creature.h"

class Generator : public Creature {
public:
    char *spawnName;            // 0x3C0: name of the object to create
    int interval;               // 0x3C4: 600 at construction
    int f3C8;                   // 0x3C8: copy of stunStart at construction
    int f3CC;                   // 0x3CC: 4 at construction
    int saved;                  // 0x3D0
    int spawnFlags;             // 0x3D4: bit 0 = spawn on trigger, bit 1 = radius trigger
    ListHead spawned;           // 0x3D8: objects created by this generator (msg_run: listDestroy, listOnewayLink)

    Generator(Point3 pos, short heading, char **tags);
    GameObject *clone();
    void msg_run();
    void msg_trigger(int id);
    void setState(int state);
    int msg_save(char *buf);
    int msg_load(char *buf);
    void msg_draw();
    _modelHeader *getModel();
};

extern "C" int strcasecmp(const char *a, const char *b);

GameObject *objectCreateByName(char *name, Point3 pos, short heading, char **tags);

#endif
