// Trigger (main/Trigger): rectangular zones that run scripts when a player enters them.
#ifndef TRIGGER_H
#define TRIGGER_H

#include "creature.h"

struct _worldHeader;
class TriggerParams;
class Trigger : public GameObject {
public:
    Point2 zoneMin;             // 0x4C: corner of the zone (copied as one 8-byte block each)
    Point2 zoneMax;             // 0x54
    char *script;               // 0x5C: name of the script public to start
    char state;                 // 0x60: 1 while a player is inside
    char scanned;               // 0x61: the TriggerParams partner was looked up
    int delay;                  // 0x64: frames until the next check, -1 = disabled
    int activator;              // 0x68: index of the player inside, -1 none
    TriggerParams *params;      // 0x6C

    Trigger(Point3 pos, char **tags);
    virtual int objectInside(GameObject *o);            // 0x88: the zone test
    GameObject *clone();
    void msg_run();
    int msg_save(char *buf);
    int msg_load(char *buf);
};

// Holds the "params" half of a trigger; enabling/disabling it toggles its owner.
class TriggerParams : public GameObject {
public:
    Trigger *owner;             // 0x4C

    TriggerParams(Point3 pos, char **tags);
    GameObject *clone();
    void msg_trigger(int on);
};

#include "map.h"

// A plain GameObject (its clone() copies 0x4C bytes), not a Trigger.
class PushTrigger : public GameObject {
public:
    PushTrigger(Point3 pos, int heading, char **tags);
    GameObject *clone();
    void msg_poke(int who);
    int msg_getPokeName(unsigned short *buf, int who);
};

unsigned short *textGetString(char *name);
void ustrcpy(unsigned short *dst, unsigned short *src);


void objectDoMyActions(GameObject *o, int on);
void objectAddToMediumRunList(GameObject *o);

int strcmp(const char *a, const char *b);

extern GameObject *currentRunningObject;
extern int activePlayer;


#endif
