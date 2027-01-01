// A random point in the unit sphere: where particles start, or which way they fly.
#ifndef INSPHERE_H
#define INSPHERE_H

template <class T> inline void inSphere(T *o, Point3 *p)
{
    do {
        p->x = (float)(int)o->eRand() * 0.0000152587890625f * 2.0f - 1.0f;
        p->y = (float)(int)o->eRand() * 0.0000152587890625f * 2.0f - 1.0f;
        p->z = (float)(int)o->eRand() * 0.0000152587890625f * 2.0f - 1.0f;
    } while (p->x * p->x + p->y * p->y + p->z * p->z > 1.0f);
}

// The same, by value.
template <class T> inline Point3 randomPoint(T *o)
{
    Point3 p;
    do {
        p.x = (float)(int)o->eRand() * 0.0000152587890625f * 2.0f - 1.0f;
        p.y = (float)(int)o->eRand() * 0.0000152587890625f * 2.0f - 1.0f;
        p.z = (float)(int)o->eRand() * 0.0000152587890625f * 2.0f - 1.0f;
    } while (p.x * p.x + p.y * p.y + p.z * p.z > 1.0f);
    return p;
}

#endif
