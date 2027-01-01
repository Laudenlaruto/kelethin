// srs/VIRaster: material creation and palette queries.
#include "viraster.h"

int VIRaster::MaterialPalHasDepthSort(int palette)
{
    const VIArray<ptrint> &list = materialPals[palette]->materials;
    for (int k = 0; k < list.size; k++) {
        if (!((VIMaterial *)list[k])->layers[0].blendMode)
            return 1;
    }
    return 0;
}
