#include "vipad.h"

VIPad::~VIPad()
{
    Close();
}

VIPad::VIPad()
{
    open = 0;
    port = 0;
    slot = 0;
}
