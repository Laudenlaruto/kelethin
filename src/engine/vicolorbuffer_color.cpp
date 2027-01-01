// VIColorBuffer: adding a vertex colour to the packet that is being built beside a VIPrimBuffer.
#include "vicolor.h"
#include "viraster_types.h"
#include "viraster_class.h"
#include "viprimbuffer.h"

// libdma.h: a tag that sends the data at an address, and one that ends a called list.
static inline void sceDmaAddRef(_sceDmaTag **tag, int count, void *addr)
{
    (*tag)->id = 0x30;
    (*tag)->next = (_sceDmaTag *)addr;
    (*tag)->count = count;
    (*tag)++;
}

static inline void sceDmaAddRet(_sceDmaTag **tag, int count)
{
    (*tag)->id = 0x60;
    (*tag)->next = 0;
    (*tag)->count = count;
    (*tag)++;
}

#define PUT(word)                               \
    data[numQWords].w[BuildI] = (word);         \
    BuildI++;                                   \
    if (BuildI == 4) {                          \
        BuildI = 0;                             \
        numQWords++;                            \
    }

int VIColorBuffer::Color(VIColor32 &c)
{
    if (BuildMLeft == 0) {
        if (numMaterials == pBuildSource->numMaterials)
            return -1;
        BuildM++;
        BuildMLeft = pBuildSource->materials[BuildM].strips;
        materials[numMaterials].material = pBuildSource->materials[BuildM].material;
        materials[numMaterials].start = numTags;
    }
    if (BuildPLeft == 0) {
        BuildP++;
        BuildPLeft = pBuildSource->strips[BuildP].count;
        switch (pBuildSource->type) {
        case 2:
            sceDmaAddRef(&pBuildDMATag, BuildPLeft * 2 + 2, &pBuildSource->data[BuildVQSource]);
            BuildVQSource += 2;
            numTags++;
            if ((BuildPLeft + 4) % 4 == 0)
                sceDmaAddRef(&pBuildDMATag, (BuildPLeft + 4) / 4, &data[numQWords]);
            else
                sceDmaAddRef(&pBuildDMATag, (BuildPLeft + 4) / 4 + 1, &data[numQWords]);
            numTags++;
            PUT(0x01000104)
            PUT((pBuildSource->strips[BuildP].count << 16) | 0x6E008004)
            break;
        default:
            return -1;
        }
    }
    VIColor32 *to = (VIColor32 *)&data[numQWords].w[BuildI];
    to->r = c.r >> 1;
    to->g = c.g >> 1;
    to->b = c.b >> 1;
    to->a = c.a >> 1;
    BuildI++;
    if (BuildI == 4) {
        BuildI = 0;
        numQWords++;
    }
    switch (pBuildSource->type) {
    case 2:
        BuildVQSource += 2;
        BuildPLeft--;
        if (BuildPLeft == 0) {
            BuildMLeft--;
            PUT(VIRaster::RStrip2Offset | 0x14000000)
            PUT(0x01000404)
            while (BuildI != 0) {
                PUT(0)
            }
            BuildVQSource++;
        }
        if (BuildMLeft == 0) {
            sceDmaAddRet(&pBuildDMATag, 0);
            numTags++;
            numMaterials++;
        }
        break;
    default:
        return -1;
    }
    return 0;
}
