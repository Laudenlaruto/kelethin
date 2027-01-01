// VIWndOptions: the options of the game: a main page and three others.
#ifndef VIWNDOPTIONS_H
#define VIWNDOPTIONS_H

#pragma interface

#include "viwndmessage.h"
#include "vibattlemusic.h"

class VIWndOptions : public VIWnd {
public:
    VIWndOptions();
    virtual ~VIWndOptions();
    virtual void OnDrawSelf();
    virtual void OnKeyUp(int key);
    virtual void OnKeyDown(int key);
    virtual void OnMessage(VIWnd *from, int message, ptrint a, ptrint b);

    int Init(VIScene *scene);
    void Free();
    int SaveAndExit();
    void Prev();
    void Next();
    void Decrement();
    void Increment();
    int Select();
    int Back();
    void DrawMainMenu();
    void DrawGameOptions();
    void DrawInterfaceOptions();
    void DrawSoundOptions();

    int unknown24;              // set to 0 by Init
    VIUIWindow window;          // 0x028: the main menu
    VIUIWindow pageWindow;      // 0x198
    VIUIWindow note;            // 0x308: about the memory card
    int page;                   // 0x478: -1 for none
    int item;                   // 0x47C
    int help;                   // 0x480
    int oldCameraType;          // 0x484: the options as they were
    unsigned char oldCameraAxis;    // 0x488
    unsigned char oldMusic;         // 0x489
    unsigned char oldOutput;        // 0x48A
    float oldMusicVolume;       // 0x48C
    float oldEffectVolume;      // 0x490
    unsigned char oldCompactKeyboard;   // 0x494
    unsigned char oldSetting92;     // 0x495
    unsigned char setting93;    // 0x496: taken over when the options are saved
    unsigned char setting94;    // 0x497
    unsigned char autoAttack;   // 0x498
    unsigned char setting97;    // 0x499
    int cursor;                 // 0x49C
    int noCard;                 // 0x4A0
    int saving;                 // 0x4A4: frames until the options are saved
    int saveFailed;             // 0x4A8
    VIWnd *child;               // 0x4AC
    VIBattleMusic music;        // 0x4B0
    VIWndMessage message;       // 0x4D0
};

#endif
