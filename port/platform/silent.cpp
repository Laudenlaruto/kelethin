// The PS2's other chips, for a game without a picture and without sound: they take what the game gives them and do nothing with it. Every function here has to
// get a real counterpart: graphics in stage 3, sound in stage 4. (What is not even here ends the program, see link.py.)
#include "drawing.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

#define NOTHING(name) int name(...) { return 0; }
#define DONE(name) int name(...) { return 1; }

void (*drawingSent)(int channel, const void *data, int quadwords);
void (*drawingLists)();
void (*drawingShown)(int fresh, int red, int green, int blue, bool black);

extern "C" {

// the sound processor and its driver
NOTHING(sceSifCheckStatRpc)
NOTHING(sceSifInitRpc)
DONE(sceSifLoadModule)
DONE(sceSifSetDma)
int sceSifDmaStat(int) { return -1; }           // the transfer is over

// the transfers to the graphics chip, and the chip
struct Channel {                                // sceDmaChan: the registers that the game touches
    unsigned chcr, pad[63];
};
Channel *sceDmaGetChan(int number)
{
    static Channel channels[10];
    return &channels[number % 10];
}
NOTHING(sceDmaReset)
int sceDmaSend(Channel *channel, void *chain)
{
    if (drawingSent)
        drawingSent(int(channel - sceDmaGetChan(0)), chain, 0);
    return 0;
}
int sceDmaSendN(Channel *channel, void *data, int quadwords)
{
    if (drawingSent)
        drawingSent(int(channel - sceDmaGetChan(0)), data, quadwords & 0xFFFF);
    return 0;
}
NOTHING(sceDmaSync)
NOTHING(sceGsResetPath)
NOTHING(sceGsSyncPath)

// the controllers: host.cpp has the rest
NOTHING(scePadSetActAlign)
NOTHING(scePadSetMainMode)
NOTHING(scePadInfoAct)
NOTHING(scePadInfoMode)
NOTHING(scePadInfoPressMode)
NOTHING(scePadEnterPressMode)
DONE(scePadGetReqState)

// interrupts: nothing interrupts the game here; host.cpp has what waits
NOTHING(AddDmacHandler)
NOTHING(EnableIntc)
NOTHING(EnableDmac)
DONE(DIntr)
DONE(EIntr)

}  // extern "C"
