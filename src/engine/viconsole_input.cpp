// VIConsole::GetInput: keys and the pad take turns.
#include "viconsole.h"

extern "C" void *memset(void *to, int value, __SIZE_TYPE__ size);

int VIConsole::GetInput(int *type, void *data, int size)
{
    int found = 0;
    if (readKeys == 1) {
        if (keyboard.Read(*(VIConsoleKey *)data) == 1) {
            *type = INPUT_KEY;
            found = 1;
        } else {
            readKeys = 0;
        }
    } else {
        readKeys = 1;
    }
    if (!found) {
        if (readPad == 1) {
            VIConsolePad *state = (VIConsolePad *)data;
            if (!VIPad::Read(*state)) {
                memset(state->buttons, 0, sizeof(state->buttons));
                padConnected = 0;
            } else {
                padConnected = 1;
            }
            *type = INPUT_PAD;
            found = 1;
            readPad = 0;
        } else {
            readPad = 1;
        }
    }
    return !found;
}
