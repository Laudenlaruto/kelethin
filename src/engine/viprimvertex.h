// The vertices of a VIPrimBuffer as they are sent: VIF unpack codes and the packed numbers they are for.
#ifndef VIPRIMVERTEX_H
#define VIPRIMVERTEX_H

#include "vimath.h"
#include "vicolor.h"
#include "vipackedvect.h"
#include "viraster_types.h"

// Not packed.
struct VIPrimVertexVUNC {
    VIQWord at;                 // 0x00
    VIQWord uv;                 // 0x10
    VIQWord normal;             // 0x20
    VIColor32F color;           // 0x30
};

struct VIPrimVertexPackVUNC {
    unsigned int code;          // 0x00
    VIVect3S16 at;              // 0x04
    short group;                // 0x0A: 1 in the scale of the position, or the number of the vertex group (VUNCG)
    VIVect2S16 uv;              // 0x0C
    short oneUV;                // 0x10: 1 in the scale of the texture coordinates
    short unknown12;
    unsigned int code2;         // 0x14
    VIVect3S8 normal;           // 0x18
    char unknown1B;
    VIColor32 color;            // 0x1C: 0 to 128
};

struct VIPrimVertexPackVUNBW {
    unsigned int code;          // 0x00
    VIVect3S16 at;              // 0x04
    VIVect2S16 uv;              // 0x0A
    short oneUV;                // 0x0E
    unsigned int code2;         // 0x10
    VIVect3S8 normal;           // 0x14
    char unknown17;
    VIVect4S8 weights;          // 0x18
    VIVect4U8 bones;            // 0x1C
};

struct VIPrimVertexPackVU {
    unsigned int code;          // 0x00
    VIVect3S16 at;              // 0x04
    VIVect2S16 uv;              // 0x0A
    short oneUV;                // 0x0E
};

// The same bytes as VIPrimVertexPackVUNC, for VIRaster's tessellation: its parts multiply themselves with the scales in the scratchpad.
// PC64: 0x70000210 and the others are addresses in the PS2's scratchpad
struct VIPrimVertexPackVUNCG {
    struct Position {
        short x, y, z;

        void Unpack(VIVect3 &out) const { out.Set(x * *(float *)0x70000210, y * *(float *)0x70000210, z * *(float *)0x70000210); }
    };
    struct TexCoord {
        short x, y;

        void Unpack(VIVect2 &out) const { out.Set(x * *(float *)0x70000214, y * *(float *)0x70000214); }
    };
    struct Normal {
        signed char x, y, z, unused;

        void Unpack(VIVect3 &out) const { out.Set(x * *(float *)0x70000218, y * *(float *)0x70000218, z * *(float *)0x70000218); }
    };
    struct Color {
        signed char r, g, b, a;

        void Unpack(VIColor32F &out) const { out.Set(r * *(float *)0x7000021C, g * *(float *)0x7000021C, b * *(float *)0x7000021C, a * *(float *)0x7000021C); }
    };

    unsigned int code;          // 0x00
    Position position;          // 0x04
    short translation;          // 0x0A: the vertex group
    TexCoord uv;                // 0x0C
    int unknown10[2];
    Normal normal;              // 0x18
    Color color;                // 0x1C
};

#endif
