// VIRasterTess: cuts polygons along planes, so that near ones are drawn right.
#ifndef VIRASTERTESS_H
#define VIRASTERTESS_H

#include "vimath.h"
#include "vicolor.h"

struct VITessVertex {
    VIVect3 position;           // 0x00
    VIVect3 normal;             // 0x0C
    VIColor32F color;           // 0x18
    VIVect2 uv;                 // 0x28

    void Interpolate(const VITessVertex &from, const VITessVertex &to, float t);
};

class VIRasterTess {
public:
    struct Node {
        VIPlane plane;          // 0x00
        int front;              // 0x10: the node for the part before the plane, or -1
        int back;               // 0x14
    };
    struct Part {
        int count;              // 0x00
        int first;              // 0x04: in partVertices
        int unknown8[2];
    };
    // a fan of vertices
    struct Result {
        int count;              // 0x00
        int first;              // 0x04: in resultVertices
    };

    int Init();
    int InitTree();
    int Tessellate(int count, VITessVertex *vertices);
    int Tessellate(int node, int count, VITessVertex *vertices);
    int StoreResult(int count, VITessVertex *vertices);
    int Split(int count, VITessVertex *in, VIPlane &plane, int &frontCount, VITessVertex *front, int &backCount, VITessVertex *back);

    Node nodes[32];             // 0x0000
    int top;                    // 0x0300: the last one of the parts, or -1
    Part parts[7];              // 0x0304
    VITessVertex partVertices[49];      // 0x0374
    VITessVertex workA[7];      // 0x0CA4: Tessellate() goes from one to the other
    VITessVertex workB[7];      // 0x0DF4
    int resultCount;            // 0x0F44
    Result results[64];         // 0x0F48
    VITessVertex resultVertices[272];   // 0x1148
};

#endif
