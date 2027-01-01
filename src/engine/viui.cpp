// Small members of srs/VIUI.
#include "viui.h"
#include "viraster_class.h"

void VIUI::SetLanguage(int newLanguage)
{
    language = newLanguage;
}

void VIUI::Begin2D()
{
    raster->Begin2D();
}

void VIUI::End2D()
{
    raster->End2D();
}

void VIUI::Close()
{
    strings.Unload();
    textures.Unload();
    sounds.Unload();
    raster = 0;
    soundDevice = 0;
    dictionary = 0;
}
