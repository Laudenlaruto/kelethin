// VIFader::Update: one step of the fade, and the black over the screen.
#include "vimath.h"
#include "vicolor.h"
#include "vitimer.h"
#include "vifader.h"
#include "viraster_class.h"

class VIDictionary;

void VIFader::Update()
{
    unsigned long now = VITimer::GetTime();
    float seconds = (long)(now - time) * 0.001f;
    time = now;
    value += rate * seconds;
    if (rate > 0.0f)
        value = value < target ? value : target;
    else
        value = value < target ? target : value;
    if (value > 0.0f) {
        raster->SetMaterial(material);
        raster->Begin2D();
        raster->BeginTriStrip();
        VIColor32F black(0.0f, 0.0f, 0.0f, value);
        raster->Color(black);
        raster->Vertex(VIVect2I(0, raster->height));
        raster->Vertex(VIVect2I(0, -1));
        raster->Vertex(VIVect2I(raster->width + 1, raster->height));
        raster->Vertex(VIVect2I(raster->width + 1, -1));
        raster->EndTriStrip();
        raster->End2D();
    }
}
