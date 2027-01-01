// VIUI::ReloadWords.
#include "viui.h"

extern "C" int printf(const char *fmt, ...);

int VIUI::ReloadWords()
{
    strings.Unload();
    unknown34 = 0;
    if (strings.Load("data\\words.txt") < 0)
        return -1;
    printf("WORDS.TXT read from disc.\n");
    return 0;
}
