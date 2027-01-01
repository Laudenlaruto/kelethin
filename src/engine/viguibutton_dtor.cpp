// Destructors of VIGUIText and the buttons.
#pragma implementation "viguidatamodel.h"
#pragma implementation "viguiobject.h"
#pragma implementation "viguitogglebutton.h"
#include "viguibutton.h"
#include "viguitogglebutton.h"

extern "C" void free(void *p);

VIGUIButton::~VIGUIButton()
{
    if (nextPage) {
        free(nextPage);
        nextPage = 0;
    }
    if (action) {
        free(action);
        action = 0;
    }
}
