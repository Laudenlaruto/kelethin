// VIFader: the black over the screen, more or less of it.
#ifndef VIFADER_H
#define VIFADER_H

#include "../ptrint.h"

class VIRaster;
class VIDictionary;

class VIFader {
public:
    VIFader();
    ~VIFader();
    int Init(VIRaster *newRaster, VIDictionary *newDictionary, float newValue);
    void Free();
    void Begin(float to, float seconds);
    void End();
    void Update();
    float Value() { return value; }
    float Amount() const { return value; }

    VIRaster *raster;           // 0x000
    VIDictionary *dictionary;   // 0x004
    float value;                // 0x008: 0 nothing, 1 all black
    float target;               // 0x00C
    float rate;                 // 0x010: each second
    ptrint material;            // 0x014
    unsigned long time;         // 0x018
};

#endif
