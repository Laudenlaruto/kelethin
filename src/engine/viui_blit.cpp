// VIUI::Blit.
#include "vidictionary.h"
#include "viuiwindow.h"
#include "viraster_class.h"
#include "viraster_types.h"

int VIUI::Blit(int id, VIVect2I pos, VIAlphaBlendMode mode, float depth, unsigned int color)
{
    int index = -1;
    VIResourceType type;

    if (!dictionary->Find(id, type, index)) {
        return -1;
    }
    raster->Blit(index, color, pos, mode, depth);
    return 0;
}
