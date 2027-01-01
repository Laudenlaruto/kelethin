// VIKeyboard: the keyboard; its keys wait in a queue until they are read.
#ifndef VIKEYBOARD_H
#define VIKEYBOARD_H

struct VIConsoleKey {
#ifdef VIKEYBOARD_READ          // vikeyboardread.cpp, viwindowmanager_update.cpp
    unsigned char key;
#else
    signed char key;
#endif
    unsigned char flags;        // 0x01: not 0 when it went down
};

struct _lgKbdEvent {
    char pad00[4];
    unsigned short code;        // 0x04: the key
    char pad06[2];
    unsigned short state;       // 0x08: bit 1 is the shift key
    unsigned short modifiers;   // 0x0A
#ifdef VIKEYBOARD_READ
    unsigned short pressed;     // 0x0C: 1 when it went down
    unsigned short pad0E;
#endif
};

// What the keyboard table remembers of a key.
struct VIKeyState {
    char ch;
    char flag;
};

class VIKeyboard {
public:
    int f00;                    // 0x00: 1 while the device is open
    int deadKey;                // 0x04: the device handle, -1 when closed
    VIConsoleKey *queue;        // 0x08
    int nmQueued;               // 0x0C
    VIKeyState keys[0x100];     // 0x10
    int deadAccent;             // 0x210: the accent typed, waiting for a letter
    int lastAccented;           // 0x214: the letter the last accent was typed with
    int CombineDeadkey(unsigned char ch);
    VIKeyboard();
    ~VIKeyboard();
    int Init();
    void Free();
    unsigned char TranslateEvent(_lgKbdEvent *e);
    void QueueKeyEvent(VIConsoleKey *k);
    void PrepareQueueKeyEvent(VIConsoleKey *k);
    int DequeueKeyEvent(VIConsoleKey *k);
    int Read(VIConsoleKey &k);
};

#endif
