// VIKeyboard::Read (unit main/VIKeyboard), on its own.
#define VIKEYBOARD_READ          // the key as an unsigned char, and the whole event (keyboard.h)
#include "keyboard.h"

extern int gKeyboardAttached;           // 0x4865F0
extern "C" int lgKbdEnumerate(int index, void *info);
extern "C" int lgKbdEnumHint(int *hint);
extern "C" int lgKbdOpen(int index, int *handle);
extern "C" int lgKbdClose(int handle);
extern "C" int lgKbdRead(int handle, void *events);
extern "C" int lgKbdSetRepeatRate(int delay, int rate);
extern "C" int printf(const char *fmt, ...);
extern "C" void *memset(void *, int, __SIZE_TYPE__);

// What lgKbdRead gives: how many keys went down or up, and which.
struct KeyboardEvents {
    unsigned short pad00;
    unsigned short count;               // 0x02
    _lgKbdEvent first;                  // 0x04
    _lgKbdEvent rest[11];
    // The block as key `i` sees it: with that key as its first.
    KeyboardEvents *at(int i) { return (KeyboardEvents *)((_lgKbdEvent *)this + i); }
};

// Looks after the device (opens it when one is there, closes it when it is gone), turns what was typed since the last time into characters and puts them in
// the queue; then takes the oldest key off it. On the number block the keys have their other meaning when the number lock is off.
int VIKeyboard::Read(VIConsoleKey &out)
{
    switch (f00) {
    case 0: {
        char info[16];
        gKeyboardAttached = 0;
        deadAccent = 0;
        if (lgKbdEnumerate(0, info) == 0) {
            if (lgKbdOpen(0, &deadKey) == 0) {
                lgKbdSetRepeatRate(0, 0);
                memset(keys, 0, sizeof(keys));
                nmQueued = 0;
                f00 = 1;
            } else {
                deadKey = -1;
            }
        }
        break;
    }
    case 1: {
        int hint;
        KeyboardEvents got;
        gKeyboardAttached = 1;
        if (lgKbdEnumHint(&hint) != 0 || hint == 1) {
            lgKbdClose(deadKey);
            f00 = 0;
            break;
        }
        switch (lgKbdRead(deadKey, &got)) {
        case 0x8000000D:
            printf("Keyboard Buffer Overflow? Resetting...\n");
        case 0x80000000:
        case 0x80000004:
        case 0x80000006:
            lgKbdClose(deadKey);
            f00 = 0;
            break;
        case 0:
            for (int i = 0; i < got.count; i++) {
                VIConsoleKey k;
                bool down = got.at(i)->first.pressed == 1;
                int code = got.at(i)->first.code;
                k.key = 0;
                if (code >= 83 && code <= 103) {
                    if (!(got.at(i)->first.state & 1)) {
                        switch (code) {
                        case 89: k.key = 23; break;
                        case 90: k.key = 20; break;
                        case 91: k.key = 22; break;
                        case 92: k.key = 17; break;
                        case 93: k.key = 0xFF; break;
                        case 94: k.key = 18; break;
                        case 95: k.key = 24; break;
                        case 96: k.key = 19; break;
                        case 97: k.key = 21; break;
                        case 88: k.key = got.at(i)->first.modifiers & 0x22 ? 4 : 13; break;
                        case 98:
                        case 99: break;
                        }
                    }
                    if (k.key == 0xFF) {
                        k.key = 0;
                    } else if (k.key == 0) {
                        if (code == 88) {
                            k.key = got.at(i)->first.modifiers & 0x22 ? 4 : 13;
                        } else {
                            if (down) {
                                k.key = TranslateEvent(&got.at(i)->first);
                                keys[got.at(i)->first.code].ch = k.key;
                            } else {
                                k.key = keys[got.at(i)->first.code].ch;
                                keys[got.at(i)->first.code].ch = 0;
                            }
                            if (k.key)
                                keys[got.at(i)->first.code].flag = down;
                        }
                    }
                } else {
                    switch (got.at(i)->first.code) {
                    case 80: k.key = 17; break;
                    case 82: k.key = 19; break;
                    case 79: k.key = 18; break;
                    case 81: k.key = 20; break;
                    case 75: k.key = 21; break;
                    case 78: k.key = 22; break;
                    case 77: k.key = 23; break;
                    case 74: k.key = 24; break;
                    case 73: k.key = 25; break;
                    case 76: k.key = 26; break;
                    case 40: k.key = got.at(i)->first.modifiers & 0x22 ? 4 : 13; break;
                    default:
                        if (down) {
                            k.key = TranslateEvent(&got.at(i)->first);
                            keys[got.at(i)->first.code].ch = k.key;
                        } else {
                            k.key = keys[got.at(i)->first.code].ch;
                            keys[got.at(i)->first.code].ch = 0;
                        }
                        keys[got.at(i)->first.code].flag = down;
                        break;
                    }
                }
                k.flags = down;
                if (k.key)
                    PrepareQueueKeyEvent(&k);
            }
            break;
        case 0x80000007:                // one of 0x80000007 to 0x8000000C has a case of its own that does nothing: the order of the comparisons shows it
            break;
        }
        break;
    }
    }
    return DequeueKeyEvent(&out);
}
