// Small members of srs/VIConsole.
#include "viconsole.h"

void VIStopKeyboardDriver();

int VIConsole::Close()
{
    keyboard.Free();
    VIStopKeyboardDriver();
    VIPad::Close();
    return 0;
}
