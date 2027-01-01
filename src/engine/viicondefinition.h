// VIIconDefinition: what a file on the memory card looks like in the browser of the console: the file icon.sys, and the icon.
#ifndef VIICONDEFINITION_H
#define VIICONDEFINITION_H

struct VIIconColor {
    VIIconColor() { r = 0; g = 0; b = 0; a = 0; }
    VIIconColor(int ar, int ag, int ab, int aa) { r = ar; g = ag; b = ab; a = aa; }

    int r, g, b, a;
};

struct VIIconVector {
    float x, y, z, w;
};

class VIIconDefinition {
public:
    VIIconDefinition();
    ~VIIconDefinition();
    int SetTitle(const char *text);
    void SetIcon(void *data, int size);
    unsigned short Ascii2Sjis(char c);
    void AsciiString2Sjis(char *text, unsigned short *to);

    unsigned int magic;         // 0x000: PS2D
    short unknown4;
    short secondLine;           // 0x006: where it starts, in bytes
    int unknown8;
    int transparency;           // 0x00C
    VIIconColor corners[4];     // 0x010: of the background
    VIIconVector lights[3];     // 0x050: where they come from
    VIIconVector lightColors[3];    // 0x080
    VIIconVector ambient;       // 0x0B0
    unsigned short title[34];   // 0x0C0
    char icon[64];              // 0x104: names of files
    char copyIcon[64];          // 0x144
    char deleteIcon[64];        // 0x184
    char unknown1C4[512];
    void *iconData;             // 0x3C4
    int iconSize;               // 0x3C8
};

#endif
