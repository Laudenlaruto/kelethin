// srs/VISimpleSprite: picking against the sprite's primitive buffer.
#include "viscene.h"
#include "viraster_class.h"

class VIPickSegment;
class VISceneFilter;

int VISimpleSprite::Pick(VIPickSegment &segment, VISceneFilter &filter, VIScene &scene, VIRaster &raster)
{
    int colors = scene.GetNextColorBuffer();
    if (colors >= 0)
        return raster.PickPrimBuffer(segment, primBuffer, colors, materialPal);
    return raster.PickPrimBuffer(segment, primBuffer, materialPal);
}
