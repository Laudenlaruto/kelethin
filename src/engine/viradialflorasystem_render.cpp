// VIRadialFloraSystem::Render: the plants around the camera, the farthest first.
#define VIMATRIX44_CTOR
#include "viradialflora.h"
#include "vicamera.h"
#include "viraster_class.h"

extern "C" void qsort(void *base, __SIZE_TYPE__ count, __SIZE_TYPE__ size, int (*compare)(const void *, const void *));

int VIRadialFloraSystem::Render(VICamera &camera)
{
    VIMatrix44 identity;
    VIMatrix44 modelView;
    int i;
    drawCount = 0;
    identity.Identity();
    for (i = 0; i < 9; i++)
        if (swatches[i] && !camera.frustum.Cull(swatches[i]->box, identity))
            DrawSwatch(i, camera);
    qsort(order, drawCount, sizeof(VIRadialFloraOrder), QSortCompare);
    for (i = drawCount - 1; i >= 0; i--) {
        VIRadialFloraSwatch *swatch = swatches[order[i].swatch];
        modelView.Mul(swatch->plants[order[i].plant].matrix, camera.worldToView);
        raster->SetModelView(modelView);
        float alpha = 1.0f;
        if (order[i].distance > 10.0f)
            alpha = 1.0f - (order[i].distance - 10.0f) / 30.0f;
        raster->DrawPrimBuffer(swatch->plants[order[i].plant].buffer, swatch->plants[order[i].plant].texture, alpha, 3);
    }
    return 0;
}
