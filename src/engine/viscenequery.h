// What a query of the scene finds: actors, or what sounds and shines at a place.
#ifndef VISCENEQUERY_H
#define VISCENEQUERY_H

#include "viscenefwd.h"
#include "vicontainers.h"
#include "vimap.h"
#include "vimath.h"

class VISceneQuery {
public:
    virtual int FilterActor(VIScene &scene, ptrint index);
    int Init();
    int Init(int n);
    int Clear();
    int EndQuery();
    int NumObjects();
    ptrint Object(int index);

    int limit;                  // 0x00
    VIVector<ptrint> found;     // 0x04
    VIMultiMap<float, ptrint> actors;   // 0x10: by the distance, until EndQuery()
};

// A sprite that sounds or shines, and where.
struct VIEmitterEntry {
    ptrint actor;               // 0x00
    int sprite;                 // 0x04
    VIMatrix44 world __attribute__((aligned(16)));      // 0x10
};

class VIEmitterQuery {
public:
    int Init(int count, VISpriteType spriteType);
    int Clear();

#ifdef VIEMITTERQUERY_ENTRIES   // viscene_timeofday.cpp, where retail walks through them by the address of the query
    int Begin() const { return entries.Begin(); }
    int End() const { return entries.End(); }
    int Next(int i) const { return entries.Next(i); }
    VIEmitterEntry &operator[](int i) const { return entries[i]; }
#endif

    VISpriteType type;          // 0x00
    int limit;                  // 0x04
    ptrint actor;               // 0x08: the one that is looked at, -1 for none
    int sprite;                 // 0x0C: the same, -1 for none
    VIMultiMap<float, VIEmitterEntry> entries;  // 0x10: by the distance
};

#endif
