// advanceRealState (main/GameObject), on its own.
#define NETPARTNER_LINK
#define NETPARTNER_HISTORY
#include "net.h"
#include "creature.h"
#include "player.h"
#include "pad.h"
#include "controlpack.h"

extern int objectIgnoreFlags;
extern char netPrediction;
extern char netLogDisable;
extern char netTrueStep;
extern signed char netForceLocalUpdate;
extern char levelName[];
extern pad pad[4];
extern struct pad netLocalPad[4];
void coreGameStep(int n, int unused);
void worldPlotRouteProcess(int);
void objectAddToGrid(GameObject *o);
void compareStatePackets(statePacket *a, statePacket *b, int who);

// Takes the game `steps` frames on, with the controllers of all players for each; then the player on this computer gets a new copy to run ahead with.
void advanceRealState(int steps)
{
    int local = localPlayer(0);
    int pressed[4], repeat[4];
    for (int i = 0; i < 4; i++) {
        pressed[i] = netLocalPad[i].pressed;
        repeat[i] = netLocalPad[i].repeat;
    }
    int step = 0;
    if (step < steps) {
        objectIgnoreFlags = 0x20000;
        for (; step < steps; step++) {
            int shown = frameNm;
            if (levelName[0])
                continue;
            frameNm = trueNetFrameNm;
            for (int i = 0; i < nmPartners; i++) {
                NetPartner *partner = &partners[i];
                if (partner->link.disconnected)
                    continue;
                NetPartner::Frame *f = &partner->history[trueNetFrameNm & 0xFF];
                if (i == local) {
                    NetPartner::Frame frame = *f;
                    unsigned short packed[256];
                    BitBufferWriter w;
                    BitBufferReader r;
                    start(&w, packed);
                    compLocalCompressor.compress(&w, &frame.state, 1);
                    begin(&r, packed);
                    compLocalDecompressor.decompress(&r, &frame.state, 1, 0);
                    f = &frame;
                }
                padProcessData(&pad[i], (padUnprocessedData *)&f->state, (padStateData *)&partner->padState);
                netCameraYaw[i] = f->state.yaw;
                if (f->length) {
                    int left = f->length;
                    int at = f->offset;
                    unsigned char message[256];
                    do {
                        int size = partner->sendBuf[(at + 1) & 0x1FFF];
                        for (int k = 0; k < size; k++)
                            message[k] = partner->sendBuf[(at + 2 + k) & 0x1FFF];
                        msgHandler[partner->sendBuf[at]](message, size);
                        left = left - size - 2;
                        at = (at + size + 2) & 0x1FFF;
                    } while (left);
                    if (i != local)
                        partner->messageHead = at;
                }
            }
            if ((frameNm & 0x3F) == 0) {
                for (int i = 0; i < nmPlayers; i++) {
                    for (int page = 0; page < 3; page++) {
                        PlayerGold::InventoryPage *p = &player[i].pages[page];
                        for (int k = 0; k < p->used; k++)
                            ;
                    }
                }
            }
            netTrueStep = 1;
            for (int i = 0; i < nmPartners; i++) {
                if (partners[i].link.kicked && partners[i].link.kickFrame == trueNetFrameNm && player[i].creature) {
                    player[i].creature->flags &= ~0x400000;
                    player[i].creature->msg_hurt(1000000.0f, 0, 0x20000040);
                    ((Player *)player[i].creature)->playerDamageHandler();
                }
            }
            coreGameStep(1, 2);
            if (localPredictedPlayer && player[local].creature) {
                localPredictedPlayer->flags |= player[local].creature->flags & 0x100;
                player[local].creature->flags &= ~0x100;
            }
            netTrueStep = 0;
            worldPlotRouteProcess(1);
            trueNetFrameNm++;
            frameNm = shown;
            statePacket *s = &partners[local].states[trueNetFrameNm & 0xFF];
            s->active = trueNetFrameNm;
            s->pad04 = frameNm;
            s->frame = logChecksum + syncRandState;
            for (int i = 0; i < nmPlayers; i++) {
                if (player[i].creature) {
                    s->frame += (int)player[i].creature->pos.x;
                    s->frame += (int)player[i].creature->pos.y;
                    s->frame += (int)player[i].creature->pos.z;
                }
            }
            for (int i = 0; i < nmPartners; i++) {
                if (partners[i].link.isLocal)
                    continue;
                if (partners[i].link.disconnected)
                    continue;
                if (partners[i].states[s->active & 0xFF].active == s->active)
                    compareStatePackets(s, &partners[i].states[s->active & 0xFF], i);
            }
            for (int i = 0; i < 4; i++) {
                netLocalPad[i].pressed = 0;
                netLocalPad[i].repeat = 0;
            }
        }
    }
    for (int i = 0; i < 4; i++) {
        netLocalPad[i].pressed = pressed[i];
        netLocalPad[i].repeat = repeat[i];
    }
    objectIgnoreFlags = 0x200000;
    if (player[local].creature) {
        int flags = 0;
        if (localPredictedPlayer)
            flags = localPredictedPlayer->flags;
        if (netForceLocalUpdate > 0)
            netForceLocalUpdate--;
        frameNm = derivedFrameNm = trueNetFrameNm;
        netPrediction = 1;
        netLogDisable = 1;
        int me = localPlayer(0);
        delete localPredictedPlayer;
        compImmediateCompressor = compLocalCompressor;
        compImmediateDecompressor = compLocalDecompressor;
        *(padStateData *)localPlayerPadState = *(padStateData *)&partners[local].padState;
        int seed = syncRandState;
        localPredictedPlayer = (Creature *)player[me].creature->clone();
        syncRandState = seed;
        localPredictedPlayer->flags &= ~0x200000;
        localPredictedPlayer->flags |= 0x20000;
        localPredictedPlayer->flags |= flags & 0x100;
        player[me].creature->flags |= 0x200000;
        objectAddToGrid(localPredictedPlayer);
        netLogDisable = 0;
        netPrediction = 0;
    }
}
