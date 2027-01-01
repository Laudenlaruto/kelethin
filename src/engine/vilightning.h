// VILightning: bolts between two places, each a line that three waves bend (srs/VILightning).
#ifndef VILIGHTNING_H
#define VILIGHTNING_H

#include "vimath.h"
#include "vicolor.h"

class VIRaster;

// A wave of random offsets that goes from one set to the other.
class VIBoltHarmonic {
public:
    int Create(int newCount, float newSize, float newSpeed);
    inline void Init(float newSpeed, float newSize);    // vilightning_bolt.cpp, which has it
    void GenerateSamples(int set);
    VIVect3 Sample(int index);
    void Update(int time);

    int unknown0;
    VIVect3 samples[2][17];     // 0x004
    int count;                  // 0x19C
    float phase;                // 0x1A0: between the two sets
    float speed;                // 0x1A4
    float size;                 // 0x1A8
};

class VIBolt {
public:
    VIBolt();
    void Reset();
    void Update(int time, VIVect3 &from, VIVect3 &to, VIMatrix44 &matrix);

    VIBoltHarmonic harmonics[3];    // 0x000: of 4, 8 and 16 parts
    VIVect3 points[17];             // 0x504
    VIMatrix44 matrix;              // 0x5D0
};

class VILightning {
public:
    // What was drawn some time ago: it fades.
    struct Trace {
        int count;              // 0x000
        VIVect3 points[4][17];  // 0x004
    };

    VILightning();
    ~VILightning();
    void SetLocation(const VIVect3 &from, const VIVect3 &to);
    void Update(int milliseconds);
    void Render(VIRaster &raster);
    void RenderBoltVertices(VIRaster &raster, VIVect3 *points, int age);
    float Charge() const;
    void SetCharge(float newCharge);
    void SetColor(const VIColor32F &newColor);
    void SetMaxBranchCount(int count);

    VIVect3 start;              // 0x0000
    VIVect3 end;                // 0x000C
    int unknown18[2];
    VIMatrix44 matrix __attribute__((aligned(16)));     // 0x0020: the bolt goes along one of the axes
    int time;                   // 0x0060: until the next bolts
    int boltCount;              // 0x0064
    int unknown68[2];
    VIBolt bolts[4];            // 0x0070
    VIColor32F color;           // 0x18B0
    int maxBranchCount;         // 0x18C0
    float brightness;           // 0x18C4
    float charge;               // 0x18C8
    int traceTime;              // 0x18CC: until the next trace
    int trace;                  // 0x18D0: the newest one
    int traceCount;             // 0x18D4
    Trace traces[3];            // 0x18D8
};

#endif
