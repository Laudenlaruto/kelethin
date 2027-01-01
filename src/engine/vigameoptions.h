// VIGameOptions: the settings of the player that are saved on the memory card.
#ifndef VIGAMEOPTIONS_H
#define VIGAMEOPTIONS_H

class VIGameOptions {
public:
    VIGameOptions();
    int Load();
    int Save();
    void SetDefaults();
    const char *Username() const;
    void SetUsername(const char *name);
    const char *Password() const;
    void SetPassword(const char *text);
    const unsigned short *HomeShardName() const;
    void SetHomeShardName(const unsigned short *name);

    // Inline functions of ours: retail reads the bytes as an int returned by one.
    int CameraType() const { return cameraType; }
    int CameraAxis() const { return cameraAxis; }
    int CompactKeyboard() const { return compactKeyboard; }
    int Music() const { return music; }
    int Output() const { return output; }
    int Setting92() const { return !unknown92; }
    void SetCameraType(int type) { cameraType = type; }

    int version;                // 0x000
    unsigned char music;        // 0x004: the piece of battle music
    unsigned char output;       // 0x005
    unsigned char cameraType;   // 0x006
    unsigned char cameraAxis;   // 0x007
    float musicVolume;          // 0x008
    float effectVolume;         // 0x00C
    char username[64];          // 0x010
    char password[64];          // 0x050
    char unknown90;
    unsigned char compactKeyboard;  // 0x091
    unsigned char unknown92;
    unsigned char unknown93;
    unsigned char unknown94;
    unsigned char autoAttack;   // 0x095
    unsigned char unknown96;
    unsigned char unknown97;
    unsigned short homeShardName[32];   // 0x098
    char unknownD8[0x3FC - 0xD8];
    int magic;                  // 0x3FC
};

VIGameOptions *VIGetGameOptions();

#endif
