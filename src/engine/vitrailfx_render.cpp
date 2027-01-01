// srs/VITrailFx: drawing a trail as two sided strips.
#include "../ptrint.h"
#include "vimath.h"
#include "vicolor.h"
#include "vilist.h"
#include "viraster_class.h"
#include "vicamera.h"
#include "vitrailfx.h"

extern ptrint sMaterialHandle_0118E7D8;

int VITrailFx::Render(VIRaster &raster, VICamera &camera)
{
    if (segments.Length() < 2)
        return 0;
    raster.SetModelView(camera.worldToView);
    raster.SetMaterial(sMaterialHandle_0118E7D8);
    int vertices = 0;
    raster.BeginTriStrip();
    SEGMENT *segment;
    for (segment = (SEGMENT *)segments.head; segment->next; segment = (SEGMENT *)segment->next) {
        segment->Fade(life);
        raster.Color(segment->colors[0]);
        raster.Vertex(segment->edges[0]);
        raster.Color(segment->colors[1]);
        raster.Vertex(segment->edges[1]);
        vertices += 2;
        if (vertices == 24) {
            raster.EndTriStrip();
            vertices = 0;
            if (segment->next->next) {
                raster.BeginTriStrip();
                raster.Color(segment->colors[0]);
                raster.Vertex(segment->edges[0]);
                raster.Color(segment->colors[1]);
                raster.Vertex(segment->edges[1]);
                vertices = 2;
            }
        }
    }
    if (vertices)
        raster.EndTriStrip();
    vertices = 0;
    raster.BeginTriStrip();
    for (segment = (SEGMENT *)segments.head; segment->next; segment = (SEGMENT *)segment->next) {
        segment->Fade(life);
        raster.Color(segment->colors[1]);
        raster.Vertex(segment->edges[1]);
        raster.Color(segment->colors[0]);
        raster.Vertex(segment->edges[0]);
        vertices += 2;
        if (vertices == 24) {
            raster.EndTriStrip();
            vertices = 0;
            if (segment->next->next) {
                raster.BeginTriStrip();
                raster.Color(segment->colors[1]);
                raster.Vertex(segment->edges[1]);
                raster.Color(segment->colors[0]);
                raster.Vertex(segment->edges[0]);
                vertices = 2;
            }
        }
    }
    if (vertices)
        raster.EndTriStrip();
    return 0;
}
