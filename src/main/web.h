// Unit main/Web: the poison spit of the spiders; only the members decompiled so far.
#ifndef WEB_H
#define WEB_H

#include "gameobject.h"
#include "webstrand.h"

class SmallSpider : public Creature {
public:
    SmallSpider(Point3 pos, short h, char **tags);
    void msg_run();
    void msg_collision(GameObject *other);
    void msg_draw();
    GameObject *clone();
    void setState(int newState);
};

class PoisonProjectile : public Projectile {
public:
    int modelIndex;             // 0x54: resource of its model
    int textureIndex;           // 0x58: resource of its texture
    int animIndex;              // 0x5C: resource of its animation
    int f60;                    // 0x60
    AnimationState animation;   // 0x64
    Point3 target;              // 0x8C
    int hit;                    // 0x98: set once it touches something that is not on its owner's side
    int expires;                // 0x9C: frame it gives out (300 frames after it starts)
    float scale;               // 0xA0
    float fA4;                  // 0xA4: height it was spat from
    PoisonProjectile(resourceMap *map, int model, int texture, int anim, int unk, Point3 from, Point3 to, int h,
                     float s, Creature *owner);
    void msg_draw();
    void msg_run();
    void msg_collision(GameObject *other);
};


#endif
