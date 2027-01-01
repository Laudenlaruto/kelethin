// runPrediction (main/GameObject), on its own.
#define NETPARTNER_LINK
#define NETPARTNER_HISTORY
#include "net.h"
#include "creature.h"
#include "pad.h"
#include "controlpack.h"

extern int objectIgnoreFlags;
extern char netPrediction;
extern char netPredictionFastForward;
extern char netLogDisable;
extern pad pad[4];
int engineGetAIStepCount();
int netGetLocalPlayerNm(int n);

inline void rbegin(BitBufferReader *r, unsigned short *data)
{
    r->data = data;
    r->pos = 0;
}

// Retail keeps 160 bytes on the stack (0x240 to 0x2E0, two objects of 0x50 bytes) that nothing uses, and between start() and compress() it takes the address of
// the writer a second time and reads its data pointer back (0x0012A39C to 0x0012A3C0), as the compiler does behind a loop that it has taken out. A try with
// a coder and a decoder of its own, which never runs, leaves exactly that. What it was for is a guess.
static const int debugPack = 0;

// Lets the player on this computer run ahead of the game, which waits for what comes over the net: his copy goes through the frames up to now with the
// controller as it was (packed and unpacked, so that he sees what the others will see), and everything else stays as it is.
void runPrediction(int)
{
    if (!localPredictedPlayer) {
        for (int i = 0; i < engineGetAIStepCount(); i++)
            gameCam->Update();
        return;
    }
    int local = netGetLocalPlayerNm(0);
    objectIgnoreFlags = 0x200000;
    Creature *real = player[local].creature;
    if (frameNm < localNetFrameNm) {
        for (; frameNm < localNetFrameNm; frameNm++) {
            netLogDisable = 1;
            netPrediction = 1;
            NetPartner::Frame *h = &partners[local].history[frameNm & 0xFF];
            NetPartner::Frame frame = *h;
            {
                unsigned short packed[256];
                BitBufferWriter w;
                BitBufferReader r;
                start(&w, packed);
                rbegin(&r, packed);
                if (debugPack) {
                    CCompress c = compImmediateCompressor;
                    CDecompress d = compImmediateDecompressor;
                    c.compress(&w, &frame.state, 1);
                    d.decompress(&r, &frame.state, 1, 0);
                }
                compImmediateCompressor.compress(&w, &frame.state, 1);
                compImmediateDecompressor.decompress(&r, &frame.state, 1, 0);
            }
            padProcessData(&pad[local], (padUnprocessedData *)&frame.state, (padStateData *)localPlayerPadState);
            netCameraYaw[local] = frame.state.yaw;
            if (player[local].creature)
                player[local].creature = localPredictedPlayer;
            int seed = syncRandState;
            float hp = player[local].hp;
            float energy = player[local].energy.current;
            if (frameNm < localNetFrameNm - engineGetAIStepCount()) {
                netPredictionFastForward = 1;
                localPredictedPlayer->flags |= 0x4000000;
            } else {
                netPredictionFastForward = 0;
                localPredictedPlayer->flags &= ~0x4000000;
            }
            localPredictedPlayer->msg_run();
            if (!netPredictionFastForward)
                gameCam->Update();
            player[local].hp = hp;
            player[local].energy.current = energy;
            syncRandState = seed;
            player[local].creature = real;
        }
        netLogDisable = 0;
        netPrediction = 0;
    }
    Creature *c = player[local].creature;
    if (c) {
        Creature *copy = localPredictedPlayer;
        if (copy) {
            copy->glow = c->glow;
            copy->flash = c->flash;
        }
    }
}
