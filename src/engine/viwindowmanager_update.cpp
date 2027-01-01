// VIWindowManager::Update: the keys and the buttons go to the window in front, and the windows are drawn.
#define VIKEYBOARD_READ
#include "viwindowmanager.h"
#include "vikeyboard.h"

#define PAD_KEYS 128

int VIWindowManager::Update()
{
    VIConsoleKey key;
    VIConsolePad now;
    if (VIWnd::mFocus) {
        if (keyboard && keyboard->Read(key) == 1) {
            if (key.flags) {
                if (VIWnd::mFocus)
                    VIWnd::mFocus->OnKeyDown(key.key);
            } else {
                if (VIWnd::mFocus)
                    VIWnd::mFocus->OnKeyUp(key.key);
            }
        }
        if (pad && pad->Read(now)) {
            for (int i = 0; i < 20; i++) {
                if ((last.buttons[i] != 0.0f) != (now.buttons[i] != 0.0f)) {
                    if (now.buttons[i] != 0.0f) {
                        if (VIWnd::mFocus)
                            VIWnd::mFocus->OnKeyDown(PAD_KEYS + i);
                    } else {
                        if (VIWnd::mFocus)
                            VIWnd::mFocus->OnKeyUp(PAD_KEYS + i);
                    }
                }
            }
            last = now;
        }
    }
    if (root && root->visible)
        root->OnDraw();
    return VIWnd::mFocus != 0;
}
