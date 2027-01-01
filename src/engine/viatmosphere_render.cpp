// VIAtmosphere::RenderWeather: the drops, of one or of two kinds.
#define VIPLANE_CTOR
#include "vicamera.h"
#include "vimaterial.h"
#include "viraster_class.h"
#include "viscene.h"
#include "viatmosphere.h"
#include "vibillboard.h"

void VIAtmosphere::RenderWeather(VIScene &scene, VICamera &camera)
{
    if (!active || intensity == 0.0f)
        return;

    VIRaster *raster = scene.raster;
    VIBBox box;
    VIPlane plane;
    VIBillboard *billboard;
    VIVect3 up;
    VIVect3 flat;
    int left;
    int count;
    int i;
    float size;
    float width;
    float height;

    raster->SetModelView(camera.worldToView);
    int total = (int)(intensity * dropCapacity);
    total = total < dropCapacity ? total : dropCapacity;
    total = total < 0 ? 0 : total;
    int first = (int)(total * effectMix);
    plane = camera.frustum.Plane(0);
    up = plane.n;
    flat = up;
    flat.y = 0.0f;
    flat.Normalize();
    float edge = 1.0f - up.Dot(flat);
    if (first > 0 && first < total) {
        for (int kind = 0; kind < 2; kind++) {
            int begin = kind ? first : 0;
            int end = kind ? total : first;
            raster->SetMaterial(dropMaterials[1 - kind]);
            left = kind ? total - first : first;
            size = dropSizes[1 - kind] * particleScale;
            width = size - size * narrower[kind] * edge;
            height = size - size * lower[kind] * edge;
            billboard = 0;
            for (i = begin; i < end; i++) {
                if (!billboard)
                    count = raster->BeginBillboards(&billboard, left);
                DROP *drop = &drops[i];
                billboard->position = drop->position;
                billboard->position.x += dropOffset.x;
                billboard->position.y += dropOffset.y;
                billboard->position.z += dropOffset.z;
                billboard->width = width;
                billboard->height = height;
                if (billboard->position.Dot(plane.n) + plane.d > -1.5f) {
                    billboard->width = 0.0f;
                    billboard->height = 0.0f;
                }
                billboard->flags = 0;
                billboard->color = drop->color;
                billboard++;
                left--;
                if (--count == 0) {
                    raster->EndBillboards();
                    billboard = 0;
                }
            }
            if (billboard) {
                raster->EndBillboards();
                billboard = 0;
            }
        }
    } else {
        raster->SetMaterial(dropMaterials[first ? 1 : 0]);
        left = total;
        size = dropSizes[first ? 1 : 0] * particleScale;
        width = size - size * narrower[first ? 1 : 0] * edge;
        height = size - size * lower[first ? 1 : 0] * edge;
        billboard = 0;
        for (i = 0; i < total; i++) {
            if (!billboard)
                count = raster->BeginBillboards(&billboard, left);
            DROP *drop = &drops[i];
            billboard->position = drop->position;
            billboard->position.x += dropOffset.x;
            billboard->position.y += dropOffset.y;
            billboard->position.z += dropOffset.z;
            billboard->width = width;
            billboard->height = height;
            if (billboard->position.Dot(plane.n) + plane.d > -1.5f) {
                billboard->width = 0.0f;
                billboard->height = 0.0f;
            }
            billboard->flags = 0;
            billboard->color = drop->color;
            billboard++;
            left--;
            if (--count == 0) {
                raster->EndBillboards();
                billboard = 0;
            }
        }
        if (billboard) {
            raster->EndBillboards();
            billboard = 0;
        }
    }
    RenderSplashes(scene, camera);
}
