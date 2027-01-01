// VIFader: destructor.
#include "vifader.h"

VIFader::~VIFader()
{
    Free();
}

VIFader::VIFader()
{
    material = -1;
}

void VIFader::End()
{
    value = target;
    rate = 0;
}
