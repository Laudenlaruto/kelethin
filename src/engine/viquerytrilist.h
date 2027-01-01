// VIQueryTriList: the triangles in a box that look into a direction.
#ifndef VIQUERYTRILIST_H
#define VIQUERYTRILIST_H

#include "viclipstack.h"

struct VIQueryTri {
    int material;               // 0x00
    VIVect3 a, b, c;            // 0x04
};

class VIQueryTriList {
public:
    VIQueryTriList();
    int Intersect(int material, const VIVect3 &a, const VIVect3 &b, const VIVect3 &c);
    int Allocate();
    ~VIQueryTriList();
    int Init(int newCapacity, const VIBBox &box, const VIVect3 &newDirection, float angle);
    int Reset(const VIBBox &box, const VIVect3 &newDirection, float angle);
    int Clear();
    int Volume(const VIBBox &box);
    int Size() const { return count; }
    VIQueryTri &operator[](int i) { return triangles[i]; }

    int count;                  // 0x00
    int capacity;               // 0x04
    VIQueryTri *triangles;      // 0x08
    VIClipper clipper;          // 0x0C
    VIVect3 direction;          // 0x1C
    float minimum;              // 0x28: the cosine of the largest angle
    VIPlane planes[6];          // 0x2C: of the box
};

#endif
