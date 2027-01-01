// VICollide and what it takes: moving spheres, rays and the buffers of triangles.
#ifndef VICOLLIDE_H
#define VICOLLIDE_H

#include "vicollray.h"
#include "vicollsphere.h"
#include "vicontainers.h"
#include "vidictionary.h"
#include "vipackedvect.h"
#include "viquerytrilist.h"

// Everything that is not further than `radius` from the axis between two planes.
class VICylinder {
public:
    int PointInSolid(const VIVect3 &point);

    VIVect3 base;               // 0x00
    VIVect3 axis;               // 0x0C: a unit vector
    float length;               // 0x18
    float radius;               // 0x1C

    VICylinder() { base.Set(0.0f, 0.0f, 0.0f); axis.Set(0.0f, 0.0f, 0.0f); length = 0.0f; radius = 0.0f; }
#ifdef VICOLLIDE_SET            // vicollide_capsule.cpp
    void Set(const VIVect3 &b, const VIVect3 &a, float l, float r) { base = b; axis = a; length = l; radius = r; }
#endif
};

// The same with a half sphere at both ends.
class VICapsule {
public:
    int PointInSolid(const VIVect3 &point);

    VIVect3 base;               // 0x00
    VIVect3 axis;               // 0x0C: a unit vector
    float length;               // 0x18
    float radius;               // 0x1C

    void Set(const VIVect3 &newBase, const VIVect3 &newAxis, float newLength, float newRadius) { base = newBase; axis = newAxis; length = newLength; radius = newRadius; }
    VICapsule() { base.Set(0.0f, 0.0f, 0.0f); axis.Set(0.0f, 0.0f, 0.0f); length = 0.0f; radius = 0.0f; }
#ifdef VICOLLIDE_SET            // vicollide_capsule.cpp
    VICapsule(const VICapsule &c) { base = c.base; axis = c.axis; length = c.length; radius = c.radius; }
#endif
};

enum VICollBufferType { COLLBUFFER_V, COLLBUFFER_PACKV, COLLBUFFER_VGF, COLLBUFFER_PACKVGF };

// A buffer of triangles to collide with: groups of strips.
class VICollBuffer : public VIResource {
public:
    struct Face {               // a group: BeginPrimGroup()
        int strips;             // 0x00: how many
        int vertices;           // 0x04: how many
        VIBBox box;             // 0x08
    };

    struct Strip {
        short material;         // 0x00
        short count;            // 0x02: vertices
        VIBBox box;             // 0x04
    };

    // COLLBUFFER_PACKVGF
    struct VertexPackVGF {
        VIVect3S16 at;          // 0x00
        signed char group;      // 0x06
        signed char flora;      // 0x07
    };

    VICollBuffer();
    ~VICollBuffer();
    int Init(VICollBufferType newType, int newFaces, int newStrips, int newVertices);
    int CalcDataSize();
    int Allocate();
    int Clear();
    int Lock();
    int Unlock();
    int SetPacking(int bits);
    int BeginPrimGroup();
    int EndPrimGroup();
    int Begin(int material);
    int End();
    int VertexGroup(signed char group);
    int FloraType(signed char type);
    int Vertex(VIVect3 &v);
    int Vertex(VIVect3S16 &v);
    int CalcBVolumes(int numGroups, VIVect3 *groups);

    int type;                   // 0x08: a VICollBufferType; COLLBUFFER_VGF becomes PACKVGF
    int locked;                 // 0x0C
    float scale;                // 0x10: of the packed positions
    VIBBox box;                 // 0x14
    int numFaces;               // 0x2C
    int facesMax;              // 0x30
    int numStrips;              // 0x34
    int stripsMax;              // 0x38
    int numVertices;            // 0x3C
    int verticesMax;            // 0x40
    Face *faces;                // 0x44
    Strip *strips;              // 0x48
    void *vertices;             // 0x4C: these three are offsets until the data is there
    signed char currentGroup;   // 0x50
    signed char currentFlora;   // 0x51
    int dataSize;               // 0x54
    char *data;                 // 0x58
};

class VICollide {
public:
    VICollide();
    ~VICollide();
    int Init();
    int Reset();
    int Clear();
    int Close();
    int DebugResources();
    const VIMatrix44 &GetWorld() const;
    int SetWorld(const VIMatrix44 &world);
    int SetPreTranslations(int count, VIVect3 *translations);
    int CreateCollBuffer(int hold);
    VICollBuffer *CollBuffer(int index);
    int ShareCollBuffer(int index);
    int ReleaseCollBuffer(int index);
    int CollideObj(VICollSphere &sphere, int index);
    int CollideObj(VICollSphere &sphere, VICapsule &capsule);
    int CollideObj(VICollRay &ray, int index);
    int QueryObj(const VIBBox &box, VIQueryTriList &list, int index);
    int Query(const VIBBox &world, const VIBBox &local, VIQueryTriList &list, VICollBuffer &buffer);
    int QueryBufferPackVGF(const VIBBox &world, const VIBBox &local, VIQueryTriList &list, VICollBuffer &buffer);
    int Collide(VICollSphere &sphere, VICollBuffer &buffer);
    int CollideBufferV(VICollSphere &sphere, VICollBuffer &buffer);
    int CollideBufferPackV(VICollSphere &sphere, VICollBuffer &buffer);
    int CollideBufferPackVGF(VICollSphere &sphere, VICollBuffer &buffer);
    int CollideBufferV(VICollRay &ray, VICollBuffer &buffer);
    int CollideBufferPackV(VICollRay &ray, VICollBuffer &buffer);
    int CollideBufferPackVGF(VICollRay &ray, VICollBuffer &buffer);
    int Collide(VICollSphere &sphere, int material, VIVect3 &a, VIVect3 &b, VIVect3 &c);
    int Collide(VICollSphere &sphere, VIVect3 &a, VIVect3 &b);
    int Collide(VICollSphere &sphere, VIVect3 &point);
    int Collide(VICollRay &ray, int material, VIVect3 &a, VIVect3 &b, VIVect3 &c);
    int Collide(VICollSphere &sphere, VISphere &other);
    int Collide(VICollSphere &sphere, VICapsule &capsule);
    int PointInTriangle(VIVect3 &point, VIPlane &plane, VIVect3 &a, VIVect3 &b, VIVect3 &c);
    int Cull(VICollSphere &sphere, VIBBox &box);
    int Cull(VICollSphere &sphere, VISphere &other);
    int Cull(VICollRay &ray, VIBBox &box);
    int Cull(VICollRay &ray, VISphere &sphere);
    int Collide(VICollRay &ray, const VISphere &sphere);
    int CollideNoCaps(VICollRay &ray, const VICylinder &cylinder);
    int QueryBufferV(const VIBBox &world, const VIBBox &local, VIQueryTriList &list, VICollBuffer &buffer);
    int QueryBufferPackV(const VIBBox &world, const VIBBox &local, VIQueryTriList &list, VICollBuffer &buffer);
    int Collide(VICollRay &ray, VICollBuffer &buffer);

    int numBuffers;             // 0x00: tested so far
    int unknown4[3];
    VIMatrix44 matrix;          // 0x10: SetWorld()
    VIMatrix44 inverse;         // 0x50
    VIVect3 groups[32];         // 0x90: the offsets of SetPreTranslations
    VIPool<VICollBuffer *> buffers;     // 0x210
};

#endif
