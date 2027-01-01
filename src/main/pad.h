// Controller state (unit main/padInit).
#ifndef PAD_H
#define PAD_H

struct pad {
    char name[4];         // 0x00 "1-A": port and slot
    int timeout;          // 0x04 frames left before a silent pad counts as unplugged (30 when it answered)
    int buttons;         // 0x08 digital button bits held
    int pressed;          // 0x0C bits that went down this frame
    int repeat;           // 0x10 bits that went down, or auto-repeat while held
    float leftX;          // 0x14 sticks after the dead zone, -1.0 .. 1.0
    float leftY;          // 0x18
    float rightX;         // 0x1C
    float rightY;         // 0x20
    char pad24[4];
    float analogRight;    // 0x28 pressure of each button (0.0 .. 1.0)
    float analogLeft;     // 0x2C
    float analogUp;       // 0x30
    float analogDown;     // 0x34
    float analogL1;       // 0x38
    float analogL2;       // 0x3C
    float analogCircle;   // 0x40
    float analogSquare;   // 0x44
    float analogTriangle; // 0x48
    float analogCross;    // 0x4C
    float analogR1;       // 0x50
    float analogR2;       // 0x54
};

// What padProcessData keeps between frames.
struct padStateData {
    int buttons;          // 0x00 buttons of the last frame
    int heldFrames;       // 0x04 frames the same buttons have been held
};

// One controller read, as scePadRead returns it (32 bytes per pad).
struct padRaw {
    unsigned char status;     // 0x00
    unsigned char id;         // 0x01 mode in the high nibble (0x70 = analog / DualShock 2)
    unsigned char buttonsHi;  // 0x02 active-low button bits
    unsigned char buttonsLo;  // 0x03
    unsigned char rightX;     // 0x04
    unsigned char rightY;     // 0x05
    unsigned char leftX;      // 0x06
    unsigned char leftY;      // 0x07
    unsigned char pad08[8];
    unsigned char pressure0;  // 0x10
    unsigned char pressure1;  // 0x11
    unsigned char pad12[14];
};

// A controller read converted to active-high buttons and sticks.
struct padUnprocessedData {
    unsigned short buttons;   // 0x00
    unsigned char leftX;      // 0x02
    unsigned char leftY;      // 0x03
    unsigned char rightX;     // 0x04
    unsigned char rightY;     // 0x05
    unsigned char pressure0;  // 0x06
    unsigned char pressure1;  // 0x07
};

void padProcessData(pad *p, padUnprocessedData *raw, padStateData *state);
void processAnalogInput(int x, int y, float *outX, float *outY);
float padGetAnalogButton(pad *p, int button);
int padGetUnprocessedData(int index, padUnprocessedData *out);

#endif
