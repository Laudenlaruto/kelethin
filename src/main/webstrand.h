// The web strand of unit main/Web. Kept apart from web.h so monsters.h can give BlackWidow one as a member.
#ifndef WEBSTRAND_H
#define WEBSTRAND_H

#ifdef TYPEINFO_UNIT             // typeinfo1.cpp and the like: see there
#pragma interface
#endif

#include "list.h"
#include "item.h"      // Point3

class Creature;

// A strand of web the spiders spin (the Web array of the unit); only the members decompiled so far.
class Web {
public:
    int active;                 // 0x00: 1 while it is out
    float f04;                  // 0x04: how thick it is drawn
    int life;                   // 0x08: frames it lasts (40 once started)
    bool f0C;                   // 0x0C: it has hit what it was thrown at
    Point3 from;                // 0x10
    ListHead target;            // 0x1C: linked to the creature it was thrown at
    Point3 to;                  // 0x20
    int f2C;                    // 0x2C: set at start to f30 plus the delay
    int f30;
    int speed;                  // 0x34
    int f38;
    void start(Point3 from, Point3 to, int delay);
    void breakWeb();
    Web(int count, int speed);
    int bActive();
    void start(Point3 from, Creature *at, float speed, int delay);
    void draw(Point3 p);
    void run(Point3 p, int now);
    void reset();
    int bDrawing();
};

#endif
