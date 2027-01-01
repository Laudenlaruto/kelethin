// The memory card game configuration (MC_GameConfig), as far as the code decompiled so far reads it.
#ifndef MCCONFIG_H
#define MCCONFIG_H

struct ButtonSet {              // the pad buttons one player has bound
    int attack;                 // 0x00
    int spell1;                 // 0x04
    int spell2;                 // 0x08
    int action;                 // 0x0C
    int block;                  // 0x10
    int healthPotion;           // 0x14
    int energyPotion;           // 0x18
    int automap;                // 0x1C
    int weaponToggle;           // 0x20
};

struct MCConfig {
    int f00;                    // 0x00
    float brightness;           // 0x04
    float musicVolume;          // 0x08
    float sfxVolume;            // 0x0C
    int stereo;                 // 0x10
    int vibration;              // 0x14
    int dialogText;             // 0x18
    int subtitles;              // 0x1C
    int damageDisplay;          // 0x20
    int bloodLevel;             // 0x24
    int multiPlayerMarkers;     // 0x28
    int combatCamera;           // 0x2C
    int reverseCameraYaw;       // 0x30
    ButtonSet buttons[4];       // 0x34
    int chat;                   // 0xC4
    float commRecord;           // 0xC8
    float commThresh;           // 0xCC
    float commPlayback;         // 0xD0
    int commEnable;             // 0xD4
    int commEcho;               // 0xD8
    char padDC[0xFC - 0xDC];
};

extern MCConfig MC_GameConfig;

#endif
