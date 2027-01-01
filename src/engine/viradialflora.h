// VIRadialFloraSystem: the plants around the camera, made for nine squares at a time from what a zone says about its ground.
#ifndef VIRADIALFLORA_H
#define VIRADIALFLORA_H

#include "viscenefwd.h"
#include "vimath.h"
#include "vicontainers.h"

// A kind of plant.
struct VIRadialFloraModel {
    int sprite;                 // 0x00
    int buffer;                 // 0x04
    int texture;                // 0x08
    VISphere sphere;            // 0x0C
};

// How likely it is somewhere.
struct VIRadialFloraDist {
    unsigned int flags;         // 0x00
    float low;                  // 0x04
    float high;                 // 0x08
    int model;                  // 0x0C
    float f10;                  // 0x10
    float size;                 // 0x14
    float spread;               // 0x18
};

// What grows on one ground.
struct VIRadialFloraSet {
    int first;                  // 0x00: VIRadialFloraDist
    int count;                  // 0x04
    float density;              // 0x08
};

// Of a zone.
class VIZoneRadialFlora {
public:
    int Precalc(VIScene &scene);
    int Init();
    int Clear();

    VIArray<VIRadialFloraModel> &Models() { return models; }

    VIArray<VIRadialFloraModel> models; // 0x00
    VIArray<VIRadialFloraDist> dists;   // 0x08
    VIArray<VIRadialFloraSet> sets;     // 0x10
};

struct VIRadialFloraLoc {
    VIRadialFloraLoc() { zone = -1; }

    int zone;                   // 0x00
    VIVect2I grid;              // 0x04: row, column
    VIVect2I cell;              // 0x0C: of 40 units, from the center, by z and x
};

struct VIRadialFloraInst {
    VIMatrix44 matrix __attribute__((aligned(16)));     // 0x00
    VISphere sphere;            // 0x40
    int buffer;                 // 0x50
    int texture;                // 0x54
};

struct VIRadialFloraSwatch {
    VIBBox box;                 // 0x00
    VIRadialFloraLoc location;  // 0x18
    VIArray<VIRadialFloraInst> plants;  // 0x2C
};

struct VIRadialFloraOrder {
    float distance;             // 0x00
    int swatch;                 // 0x04
    int plant;                  // 0x08
};

class VIRadialFloraSystem {
public:
    VIRadialFloraSystem();
    int Update(const VIVect3 &at);
    int Render(VICamera &camera);
    int DrawSwatch(int index, VICamera &camera);
    int CreateSwatch(int index, VIRadialFloraLoc &at);
    int CreateFloraInsts(int index);
    int CalcRadialLoc(VIVect3 location, VIRadialFloraLoc &at);
    int Init(VIScene &scene);
    int Clear();
    int ReleaseSwatch(int i);
    int CalcZoneIndex(VIRadialFloraLoc &location);
    static int QSortCompare(const void *a, const void *b);

    VIScene *scene;             // 0x00
    VIRaster *raster;           // 0x04
    VICollide *collide;         // 0x08
    VIRadialFloraLoc current;   // 0x0C
    VIRadialFloraSwatch *swatches[9];   // 0x20
    int drawCount;              // 0x44
    VIRadialFloraOrder order[700];      // 0x48
};

#endif
