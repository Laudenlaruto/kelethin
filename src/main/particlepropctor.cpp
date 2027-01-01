// ParticleProp's constructor (unit main/Prop), on its own: retail has Prop's constructor inlined in it (GameObject
// constructor, Prop vtable, init, own vtable), and an inline definition would drop the out-of-line copy from prop.cpp.
#include "gameobject.h"

inline Prop::Prop(Point3 at, int c) : GameObject(at, 0, 0)
{
    init(c);
}

ParticleProp::ParticleProp(Point3 at, int c) : Prop(at, c)
{
    flags |= 0x4002;
    radius = 12.0f;
}
