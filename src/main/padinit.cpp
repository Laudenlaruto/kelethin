// Unit main/padInit: controller input and rumble.
#include "pad.h"
#include "net.h"   // netNetworkMode

extern int padVibrationEnable;
extern signed char padIndexMap[4];
extern signed char tapCount[2];
extern unsigned char actSendData[2];
extern int startInhibit;
extern int padFilter;
extern int padBackButton;
extern int padAcceptButton;

extern "C" int scePadSetActDirect(int port, int slot, unsigned char *data);
extern "C" int scePadRead(int port, int slot, padRaw *data);
extern "C" int scePadSetMainMode(int port, int slot, int offs, int lock);
extern "C" int scePadSetActAlign(int port, int slot, unsigned char *data);
extern "C" int scePadInfoPressMode(int port, int slot);
extern "C" int scePadEnterPressMode(int port, int slot);

extern "C" int scePadInit(int mode);
extern "C" int sceMtapInit();
extern "C" int scePadPortOpen(int port, int slot, unsigned char *buf);
extern "C" int sceMtapPortOpen(int port);
void padInitPadIndexMap();

extern unsigned char pad_dma_buf[];
extern struct pad pad[4];      // the variable hides the type name: write `struct pad` after this line
extern padStateData stateData[4];
extern unsigned char rdata_006E1CC0[4][32];    // the last read of each pad, bytes as scePadRead gives them: 1 = mode, 2/3 = buttons (0 = down), 4..7 = sticks, 16/17 = pressure of L1 and R1
extern char needActAlign[4];
extern unsigned char actAlignData[6];

// Per-pad rumble state.
struct Rumble {
    int small;        // 0x00 frames left of the small motor
    int big;          // 0x04 frames left of the big motor
    float bigPower;   // 0x08
    float bigDecay;   // 0x0C power lost per frame
    int f10;
    int f14;
};

extern Rumble rumphole[4];

void padSmallRumble(int pad, float strength)
{
    if (padVibrationEnable != 0) {
        int temp = (int)(strength * 60.0f);
        int index = padIndexMap[pad];
        int *ptr = &rumphole[index].small;
        if (*ptr < temp) {
            *ptr = temp;
        }
    }
}

void padInitPadIndexMap()
{
    int i = 3;
    signed char *p = &padIndexMap[3];
    for (; i >= 0; i--)
        *p-- = i;
}

void padChangeIndex(int a, int b)
{
    signed char t = padIndexMap[b];
    padIndexMap[b] = padIndexMap[a];
    padIndexMap[a] = t;
}

void padClear()
{
    Rumble *r = rumphole;
    int i = 0;
    do {
        r->bigPower = 0;
        r->small = 0;
        r->big = 0;
        r->f10 = 0;
        r->f14 = 0;
        r++;
        actSendData[0] = 0;
        actSendData[1] = 0;
        int slot = i - tapCount[0];
        int port;
        if (i < tapCount[0]) {
            slot = i;
            port = 0;
        } else {
            port = 1;
        }
        i++;
        if (slot < tapCount[port])
            scePadSetActDirect(port, slot, actSendData);
    } while (i < 4);
}

// Opens both ports and the four multitap slots of each, and clears the four pads' state.
void padInit()
{
    scePadInit(0);
    sceMtapInit();
    int i;
    for (i = 0; i < 2; i++) {
        scePadPortOpen(i, 0, pad_dma_buf + i * 0x500);
        sceMtapPortOpen(i);
    }
    for (i = 0; i < 2; i++) {
        for (int slot = 1; slot < 5; slot++)
            scePadPortOpen(i, slot, pad_dma_buf + i * 0x500 + slot * 0x100);
    }
    for (i = 0; i < 4; i++) {
        memset(&pad[i], 0, sizeof(struct pad));
        memset(&stateData[i], 0, sizeof(padStateData));
    }
    padInitPadIndexMap();
}

extern "C" int scePadGetSlotMax(int port);
extern "C" int sprintf(char *buf, const char *fmt, ...);
extern struct pad netLocalPad[4];
extern int padFrame asm("padFrame.756");   // function-local static of padProcess in retail

// Once every 180 frames re-reads how many pads each port holds (and names them); every frame reads and processes
// the four pads, copying the result for the network code.
#ifdef FAYDARK_PC
bool hostOn();
#endif

void padProcess()
{
#ifdef FAYDARK_PC
    if (hostOn()) {             // every player has a place of his own, whoever comes and goes: looking every 180 frames, the game would miss the others for so long
        tapCount[0] = 4;
        tapCount[1] = 0;
        for (int i = 0; i < 4; i++)
            sprintf(pad[i].name, "%d", padIndexMap[i] + 1);
    } else
#endif
    if (padFrame++ % 180 == 0) {
        tapCount[0] = scePadGetSlotMax(0);
        tapCount[1] = scePadGetSlotMax(1);
        if (tapCount[1] >= 2)
            tapCount[1] = 0;
        for (int i = 0; i < 4; i++) {
            int slot, port;
            if (i < tapCount[0]) {
                slot = i;
                port = 0;
            } else {
                slot = i - tapCount[0];
                port = 1;
            }
            if (tapCount[port] >= 2)
                sprintf(pad[i].name, "%d-%c", port + 1, padIndexMap[slot] + 'A');
            else
                sprintf(pad[i].name, "%d", padIndexMap[port] + 1);
        }
    }
    for (int i = 0; i < 4; i++) {
        padUnprocessedData data;
        if (padGetUnprocessedData(padIndexMap[i], &data)) {
            pad[i].timeout = 30;
        } else {
            pad[i].timeout--;
            if (pad[i].timeout < 0)
                pad[i].timeout = 0;
        }
        padProcessData(&pad[i], &data, &stateData[i]);
        if (!netNetworkMode)
            netLocalPad[i] = pad[i];
    }
}

// Counts the rumble down every frame and sends the motor strengths to a pad when they changed.
void padRunFrame()
{
    padFilter = padFilter - 1;
    if (padFilter < 0)
        padFilter = 0;
    for (int i = 0; i < 4; i++) {
        if (netNetworkMode && !netPlayerIsLocal(i))
            continue;
        if (rumphole[padIndexMap[i]].small) {
            actSendData[0] = 1;
            rumphole[padIndexMap[i]].small--;
        } else {
            actSendData[0] = 0;
        }
        if (rumphole[padIndexMap[i]].bigPower > 0.0f) {
            rumphole[padIndexMap[i]].bigPower -= rumphole[padIndexMap[i]].bigDecay;
            if (rumphole[padIndexMap[i]].bigPower < 0.0f)
                rumphole[padIndexMap[i]].bigPower = 0.0f;
        }
        if (rumphole[padIndexMap[i]].big) {
            rumphole[padIndexMap[i]].big--;
            actSendData[1] = (int)(rumphole[padIndexMap[i]].bigPower * 255.0f);
        } else {
            actSendData[1] = 0;
        }
        if (actSendData[0] == rumphole[padIndexMap[i]].f10 && actSendData[1] == rumphole[padIndexMap[i]].f14)
            continue;
        rumphole[padIndexMap[i]].f10 = actSendData[0];
        rumphole[padIndexMap[i]].f14 = actSendData[1];
        int slot, port;
        if (i < tapCount[0]) {
            slot = padIndexMap[i];
            port = 0;
        } else {
            slot = padIndexMap[i] - tapCount[0];
            port = 1;
        }
        if (netNetworkMode) {
            port = 0;
            slot = 0;
        }
        if (slot < tapCount[port])
            scePadSetActDirect(port, slot, actSendData);
    }
}


// Turns one raw read into the pad's button bits, pressures and sticks, and works out which buttons went down (and
// auto-repeat after 20 frames, every 4th frame).
static inline float bitValue(int b, int m)
{
    return (b & m) ? 1.0f : 0.0f;
}

void padProcessData(struct pad *p, padUnprocessedData *raw, padStateData *state)
{
    int last = state->buttons;
    p->buttons = raw->buttons;
    if (startInhibit) {
        p->buttons &= ~0x800;
        startInhibit--;
    }
    p->analogRight = bitValue(p->buttons, 0x2000);
    p->analogLeft = bitValue(p->buttons, 0x8000);
    p->analogUp = bitValue(p->buttons, 0x1000);
    p->analogDown = bitValue(p->buttons, 0x4000);
    p->analogCircle = bitValue(p->buttons, 0x20);
    p->analogSquare = bitValue(p->buttons, 0x80);
    p->analogTriangle = bitValue(p->buttons, 0x10);
    p->analogCross = bitValue(p->buttons, 0x40);
    p->analogL1 = raw->pressure0 * 0.0039215684f;
    p->analogR1 = raw->pressure1 * 0.0039215684f;
    p->analogL2 = (float)(p->buttons & 1);
    p->analogR2 = bitValue(p->buttons, 2);
    processAnalogInput(raw->rightX, raw->rightY, &p->rightX, &p->rightY);
    processAnalogInput(raw->leftX, raw->leftY, &p->leftX, &p->leftY);
    if (p->leftX > 0.8f)
        p->buttons |= 0x800000;
    if (p->leftX < (-0.8f))
        p->buttons |= 0x400000;
    if (p->leftY > 0.8f)
        p->buttons |= 0x200000;
    if (p->leftY < (-0.8f))
        p->buttons |= 0x100000;
    p->repeat = p->pressed = (p->buttons ^ last) & p->buttons;
    if (p->buttons && p->buttons == state->buttons) {
        state->heldFrames++;
        if (state->heldFrames > 20 && (state->heldFrames & 3) == 0)
            p->repeat = p->buttons;
    } else {
        state->heldFrames = 0;
    }
    if (padFilter) {
        int mask = padAcceptButton | padBackButton;
        p->analogRight = p->analogLeft = p->analogUp = p->analogDown = p->analogCircle = p->analogSquare = p->analogTriangle =
            p->analogCross = p->analogL1 = p->analogR1 = p->analogL2 = p->analogR2 = p->rightX = p->rightY = p->leftX = p->leftY = 0.0f;
        p->pressed &= mask;
        p->buttons &= mask;
        p->repeat &= mask;
    }
    state->buttons = p->buttons;
}

// Reads one pad and converts it; returns 1 when it holds usable analog data. A pad that is not in analog mode
// (or has to be told to enter pressure mode, or align its actuators) is configured first and reports no data.
int padGetUnprocessedData(int index, padUnprocessedData *out)
{
    int port, slot;
    if (index < tapCount[0]) {
        port = 0;
        slot = index;
    } else {
        port = 1;
        slot = index - tapCount[0];
    }
    int count = 0;
    if (slot < tapCount[port])
        count = scePadRead(port, slot, (padRaw *)rdata_006E1CC0[index]);
    memset(out, 0, 8);
    out->rightX = 0x80;
    out->rightY = 0x80;
    out->leftX = 0x80;
    out->leftY = 0x80;
    if (count > 0) {
        if ((rdata_006E1CC0[index][1] & 0xF0) != 0x70) {
            scePadSetMainMode(port, slot, 1, 3);
            needActAlign[index] = 1;
            return 0;
        }
        if (needActAlign[index]) {
            scePadSetActAlign(port, slot, actAlignData);
            needActAlign[index] = 0;
            return 0;
        }
        if (rdata_006E1CC0[index][1] != 0x79) {
            if (scePadInfoPressMode(port, slot) == 1) {
                scePadEnterPressMode(port, slot);
                return 0;
            }
        }
        out->buttons = ~(rdata_006E1CC0[index][3] | rdata_006E1CC0[index][2] << 8);
        out->rightX = rdata_006E1CC0[index][4];
        out->rightY = rdata_006E1CC0[index][5];
        out->leftX = rdata_006E1CC0[index][6];
        out->leftY = rdata_006E1CC0[index][7];
        out->pressure0 = rdata_006E1CC0[index][16];
        out->pressure1 = rdata_006E1CC0[index][17];
        return 1;
    }
    return 0;
}

// The pressure of one button; on the network the digital state stands in for it.
float padGetAnalogButton(struct pad *p, int button)
{
    if (netNetworkMode)
        return (p->buttons & button) ? 1.0f : 0.0f;
    if (button & 0x2000)
        return p->analogRight;
    if (button & 0x8000)
        return p->analogLeft;
    if (button & 0x1000)
        return p->analogUp;
    if (button & 0x4000)
        return p->analogDown;
    if (button & 0x20)
        return p->analogCircle;
    if (button & 0x80)
        return p->analogSquare;
    if (button & 0x10)
        return p->analogTriangle;
    if (button & 0x40)
        return p->analogCross;
    if (button & 4)
        return p->analogL1;
    if (button & 8)
        return p->analogR1;
    if (button & 1)
        return p->analogL2;
    if (button & 2)
        return p->analogR2;
    return 0.0f;
}

// Starts a big-motor rumble on a pad unless a longer one is running.
void padBigRumble(int pad, float strength, float power)
{
    if (padVibrationEnable != 0) {
        int temp = (int)(strength * 60.0f);
        int index = padIndexMap[pad];
        if (rumphole[index].big < temp) {
            if (power > 1.0f)
                power = 1.0f;
            if (power < 0.0f)
                power = 0.0f;
            rumphole[index].bigPower = power;
            rumphole[index].big = temp;
            rumphole[index].bigDecay = power / (float)temp;
        }
    }
}


// Stick dead zone 0.32: written with literals, as the original (retail's .lit4 holds 0.32f and the folded
// 1 / (1 - 0.32f)); declared as extern floats (D_0047FFB0/B4) GCC hoisted their loads.
void processAnalogInput(int x, int y, float *outX, float *outY)
{
    float fx = (float)(x - 0x80) * 0.0078125f;
    float fy = (float)(y - 0x80) * 0.0078125f;
    float len = sqrtf(fx * fx + fy * fy);
    if (len < 0.32f) {
        *outX = 0;
        *outY = 0;
        return;
    }
    float ratio = 0.32f / len;
    float scale = (1.0f - ratio) / (1.0f - 0.32f);
    *outX = fx * scale;
    *outY = fy * scale;
}
