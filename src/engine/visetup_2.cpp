// srs/VISetup.
#include "visetup.h"

extern "C" int printf(const char *format, ...);

int VISetup::OnError(int code, const char *message)
{
    printf("ERROR CODE %d / '%s'\n", message);
    return 1;
}
