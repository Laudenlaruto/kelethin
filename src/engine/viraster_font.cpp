// srs/VIRaster: dropping a reference to a font.
#include "vidictionary.h"
#include "virfont.h"
#include "viraster_class.h"

int VIRaster::ReleaseFont(int font, VIDictionary &dictionary)
{
    VIPool<VIRFont *> &pool = fonts;
    VIRFont *f = pool[font];
    if (--f->users <= 0) {
        if (f->id && dictionary.Remove(*f) < 0)
            return -1;
        delete f;
        if (pool.Erase(font) < 0)
            return -1;
    }
    return 0;
}
