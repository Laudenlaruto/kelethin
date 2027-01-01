// srs/VIFont.
#include "vidictionary.h"
#include "vifont.h"

extern "C" unsigned int VIHashResourceID(const char *name);

int VIFont::FontLoaded(VIDictionary *dictionary)
{
    int index;
    return dictionary->FindTyped(VIHashResourceID(sm_FontName), VIRESOURCE_FONT, index) != 0;
}
