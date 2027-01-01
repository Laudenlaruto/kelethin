// Projectile (main/GameObject), the base of what is shot or thrown.
#ifndef PROJECTILE_H
#define PROJECTILE_H

#ifdef TYPEINFO_UNIT             // typeinfo1.cpp and the like: see there
#pragma interface
#endif

#include "gameobjectbase.h"

class Projectile : public GameObject {
public:
    ListHead owner;             // who shot it, linked
    char f50;
    GameObject *clone();
    int move(Point3 delta);     // 0 free, 1 hit the floor, 2 hit something else
    Projectile(Point3, GameObject *, resourceMap *);
    Projectile();           // not defined; the subclasses' implicit constructors need one
};

#endif
