// Unit main/GameObject_3. GameObject is declared standalone here, as in stubs4.cpp (only what these functions touch).
#include "math3d.h"

#include "gameobjectbase.h"
#include "route.h"

template <class T> void swap(T &a, T &b)
{
    T t = a;
    a = b;
    b = t;
}
template void swap(int &, int &);
template void swap(short &, short &);
template void swap(float &, float &);
template void swap(RouteHeap &, RouteHeap &);
template void swap(RouteBuffer &, RouteBuffer &);

// A random number in [0, 1).
float GameObject::eRandf() { return (float)(int)eRand() * 1.52587890625e-05f; }

// Nothing happens when a plain object touches the world.
void GameObject::msg_collisionWorld(Point3 where)
{
}

// The same, returned by value.
Point3 GameObject::eRandv()
{
    Point3 v;
    do {
        v.x = 2.0f * ((float)(int)eRand() * (1.0f / 65536.0f)) - 1.0f;
        v.y = 2.0f * ((float)(int)eRand() * (1.0f / 65536.0f)) - 1.0f;
        v.z = 2.0f * ((float)(int)eRand() * (1.0f / 65536.0f)) - 1.0f;
    } while (v.x * v.x + v.y * v.y + v.z * v.z > 1.0f);
    return v;
}

// A random point inside the unit sphere (picked in the cube, retried until it fits).
void GameObject::eRandv(Point3 *v)
{
    do {
        v->x = 2.0f * ((float)(int)eRand() / 65536.0f) - 1.0f;
        v->y = 2.0f * ((float)(int)eRand() / 65536.0f) - 1.0f;
        v->z = 2.0f * ((float)(int)eRand() / 65536.0f) - 1.0f;
    } while (v->x * v->x + v->y * v->y + v->z * v->z > 1.0f);
}
