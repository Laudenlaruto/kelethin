// VIPad: the controller, with its sticks and motors.
#ifndef VIPAD_H
#define VIPAD_H

// what is pressed, how hard: 0 to 1, the sticks -1 to 1
struct VIConsolePad {
    int port;                   // 0x00
    union {
        float buttons[20];      // 0x04: all that follow
        struct {
            float rightX, rightY;
            float leftX, leftY;                     // 0x0C
            float up, down, left, right;            // 0x14
            float square, circle, triangle, cross;  // 0x24
            float l3, start, select, r3;            // 0x34
            float r1, l2, r2, l1;                   // 0x44
        };
    };
};

class VIPad {
public:
    VIPad();
    ~VIPad();
    int Init(int newPort, int newSlot);
    void Close();
    int Process(long now);
    int Read(VIConsolePad &pad);
    void VibrateLf(unsigned char power, int duration);
    void VibrateHf(int duration);
    float ScaleStick(unsigned char v);
    bool IsReady() const { return actuators == 2 && !request; }     // ours

    int port;                   // 0x00
    int slot;                   // 0x04
    long time;                  // 0x08
    long stopTimeLf;            // 0x10
    long stopTimeHf;            // 0x18
    int actuators;              // 0x20: 2 when the motors can be used
    int request;                // 0x24: a question to the controller that is not answered yet
    unsigned char power[6];     // 0x28: what the library gets for the motors: the small one (Hf), the large one (Lf), four that are not used
    int vibrating;              // 0x30
    int open;                   // 0x34
    unsigned char data[32];     // 0x38: what the library reads
    int state;                  // 0x58: not 0 while a controller is connected
};

#endif
