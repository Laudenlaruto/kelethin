// VIConsole: the controller and the keyboard together, and what the console needs before both: its drivers.
#ifndef VICONSOLE_H
#define VICONSOLE_H

#include "vipad.h"
#include "vikeyboard.h"

class VIConsole : public VIPad {
public:
    enum { INPUT_KEY = 2, INPUT_PAD = 4 };

    int Init();
    int Close();
    int Process(long now);
    int GetInput(int *type, void *data, int size);      // a VIConsoleKey or a VIConsolePad

    VIKeyboard keyboard;        // 0x060
    int padConnected;           // 0x278
    int readKeys;               // 0x27C
    int readPad;                // 0x280
};

#endif
