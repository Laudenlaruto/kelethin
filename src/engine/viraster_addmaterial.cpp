// VIRaster::AddMaterial: the packet of a material to the list for the graphics chip.
#include "vicontainers.h"
#include "viraster_types.h"
#include "vicolor.h"
#include "vimaterial.h"
#include "vieesurfcache.h"
#include "viraster_class.h"

class VISurface;
class VIRaster;

extern VIEESurfCache SurfCache;

// PC64: addresses in the PS2's scratchpad
#define SPR_MATERIAL_COLOR (*(VIColor32 *)0x70000224)

static inline void AddTag(_sceDmaTag *&tag, int id, int count, void *data)
{
    tag->id = id;
    tag->next = (_sceDmaTag *)data;
    tag->count = count;
    tag++;
}

int VIRaster::AddMaterial(ptrint index, _sceDmaTag **tag)
{
    VIMaterial &m = *(VIMaterial *)index;
    int i;
    if (!overridden) {
        for (i = 0; i < m.layerCount; i++) {
            if (m.layers[i].texture != -1) {
                if (SurfCache.Cache(*surfaces[m.layers[i].texture], m, m.layers[i], *this, tag, 0) < 0)
                    return -1;
            }
        }
        if (m.flags & 16)
            SetGSDitherMatrix(1, tag);
        else
            SetGSDitherMatrix(0, tag);
        if (m.dirty || (m.flags & 4) || m.recent == -1) {
            if (m.recent != -1) {
                recentMaterials[m.recent].material = -1;
                m.recent = -1;
            }
            i = recentMaterials.Begin();
            if (recentMaterials[i].material != -1) {
                ((VIMaterial *)recentMaterials[i].material)->recent = -1;
                recentMaterials[i].material = -1;
            }
            m.recent = recentMaterials.MoveToLast(i);
            recentMaterials[m.recent].material = index;
            recentMaterials[m.recent].size = m.ConstructDMAPacket(*this, recentMaterials[m.recent].packet);
            recentMaterials[m.recent].frame = flushes;
            materialCount++;
        } else {
            m.recent = recentMaterials.MoveToLast(m.recent);
            if (recentMaterials[m.recent].frame != flushes) {
                recentMaterials[m.recent].frame = flushes;
                materialCount++;
            }
        }
        i = m.recent;
        AddTag(*tag, 48, recentMaterials[i].size, recentMaterials[i].packet);
        if (*(int *)&SPR_MATERIAL_COLOR != *(int *)&m.emissive) {
            SPR_MATERIAL_COLOR = m.emissive;
            UploadPerMaterial(tag);
        }
        material = index;
    }
    return 0;
}
