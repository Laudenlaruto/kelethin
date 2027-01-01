// VIRaster: the packets of the materials used last.
#include "vicontainers.h"
#include "viraster_class.h"

int VIRaster::InitMaterialLRU(int count)
{
    if (ClearMaterialLRU() < 0)
        return -1;
    if (recentMaterials.Init(count) < 0)
        return -1;
    packets = new char[count * 848];
    if (!packets)
        return -1;
    for (int i = 0; i < count; i++) {
        VIRasterMaterialLRU entry;
        entry.packet = (VIQWord *)(packets + i * 848);
        entry.size = 0;
        entry.material = -1;
        entry.frame = 0;
        if (recentMaterials.Add(entry) < 0)
            return -1;
    }
    return 0;
}
