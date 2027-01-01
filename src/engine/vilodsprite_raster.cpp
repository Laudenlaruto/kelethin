// VILODSprite: the sprite for the distance.
#include "vipicksegment.h"
#include "viscene.h"
#include "vicamera.h"
#include "viraster_class.h"

class VICamera;
class VIScene;
class VISceneFilter;

int VILODSprite::Raster(VICamera &camera, VIScene &scene, VIRaster &raster, unsigned int rasterFlags)
{
    VIVect3 at;
    const VIMatrix44 &modelView = raster.GetModelView();
    if (flags & 1)
        return 0;
    at[0] = modelView.row[3].x;
    at[1] = modelView.row[3].y;
    at[2] = modelView.row[3].z;
    float distance = at.Dot(at);
    int i = 0;
    while (levels[i].distance * levels[i].distance < distance && i < count) {
        if (scene.GetSpriteType(levels[i].sprite) == 1)
            scene.GetNextColorBuffer();
        i++;
    }
    if (i != count)
        return scene.RasterSprite(camera, levels[i].sprite, rasterFlags);
    return 0;
}

int VILODSprite::Pick(VIPickSegment &segment, VISceneFilter &filter, VIScene &scene, VIRaster &raster)
{
    VIVect3 at;
    const VIMatrix44 &modelView = raster.GetModelView();
    at[0] = modelView.row[3].x;
    at[1] = modelView.row[3].y;
    at[2] = modelView.row[3].z;
    at -= segment.start;
    float distance = at.Dot(at);
    int i = 0;
    while (levels[i].distance * levels[i].distance < distance && i < count)
        i++;
    if (i != count)
        return scene.Sprite(levels[i].sprite)->Pick(segment, filter, scene, raster);
    return 0;
}
