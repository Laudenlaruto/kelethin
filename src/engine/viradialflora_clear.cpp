// VIRadialFloraSystem::Clear.
#include "viradialflora.h"

class VIRadialFloraInst;

class VIRadialFlora {
public:
    char pad0[0x2C];
    VIArray<VIRadialFloraInst> mInstances;
};

int VIRadialFloraSystem::Clear()
{
    scene = 0;
    raster = 0;
    collide = 0;
    for (int i = 0; i < 9; i++) {
        if (swatches[i]) {
            delete swatches[i];
            swatches[i] = 0;
        }
    }
    drawCount = 0;
    return 0;
}
