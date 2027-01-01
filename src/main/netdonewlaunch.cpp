// netDoNewLaunch (main/GameObject), on its own.
#define LAUNCHPEER_ALL
#include "net.h"
#include "netlobby.h"
#include "resource.h"

struct playerEntry {            // a character as the launch screen knows it
    char data[41];
};

// What comes in: as a PeerPacket, with room for a longer part of a character.
struct LaunchMessage {
    int peer;
    int kind;
    int value;
    char data[0x514];
};

// The part of a LaunchPeer that each computer tells the others: name, looks, level and the buttons.
typedef LaunchPeer::About AboutPeer;

// A character as a whole.
struct PlayerBlock {
    int w[sizeof(PlayerGold) / 4];
};

extern playerEntry playerSpecStorage[4];
extern int attackButton[4];
extern int spellButton1[4];
extern int spellButton2[4];
extern int actionButton[4];
extern int blockButton[4];
extern int healthPotionButton[4];
extern int energyPotionButton[4];
extern int automapButton[4];
extern int weaponToggleButton[4];
extern int gameDifficulty;
extern char MC_ProtectRamSlot;
int hudRunYesNo(unsigned short *text, int a, int b, int c, int d);
void showNetPlayerStatus();
void dumpMem(void *p, int len);
char *MC_GetRamSlot(int *);
void MC_NetUnPack();
void MC_SetRamNmPlayers(int n);
void MC_ReplicateFirstPlayersImportantThings();
int peerSendDataMsg(char *data, int len, int tag, sceInetAddress *addr, int port);

// The smaller one, with the limit as the first operand as in retail (0x0012EAE4 min.s $f0,$f1,$f0).
static inline float minF(float a, float b)
{
    float r;
#ifdef FAYDARK_PC
    r = a < b ? a : b;
#else
    asm("min.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
#endif
    return r;
}

// Sends a message to another computer, with our own part when `about` is given.
inline void peerMsg(const int kind, int value, sceInetAddress *addr, int port, AboutPeer *const about)
{
    PeerPacket packet;
    int flags = 0;
    packet.peer = launchPeers[netGameLaunchInfo.peerIndex].id;
    packet.word1 = kind;
    packet.word2 = value;
    if (about)
        *(AboutPeer *)packet.data = *about;
    sceInetSendTo(cd_004F3E90, lnet_buf, udpLaunchConnection, &packet, 512, &flags, addr, port, 100);
}

// The checksum of a part of a character (as peerSendDataMsg has it).
inline int dataSum(char *data, int length)
{
    int sum = 535;
    for (int i = 0; i < length; i++) {
        if (i & 1)
            sum += (data[i] * 3) ^ 0x30E15F;
        else
            sum -= (data[i] & 0x148F37) * (i & 7);
        sum += data[0];
    }
    return sum;
}

// One frame of the screen on which a net game comes together: finds the others, exchanges the characters with them and, when all are ready
// (or the host wants to begin), sets the game up. Returns 0 as long as it goes on, -1 when it is given up, 1 or 2 when the game can begin.
int netDoNewLaunch()
{
    LaunchMessage in;
    int port;
    int flags = 0;
    sceInetAddress from;
    int result = 1;
    int some = 0;
    int i;
    LaunchPeer *p;
    if (netGameLaunchInfo.hostIndex == netGameLaunchInfo.peerIndex) {
        int n = 0;
        for (int i = 1; i < netGameLaunchInfo.numPeers; i++) {
            if (launchPeers[i].state == 8)
                n++;
        }
        some = n != 0;
    }
    if (netNewLaunchMaybeQuit) {
        int answer = hudRunYesNo(textGetString("netLaunchCancelConfirm"), 0, -1, 0, 0);
        if (answer == 1) {
            netNewLaunchMaybeQuit = 0;
        } else if (answer == 2) {
            result = -1;
            goto done;
        }
    }
    if (netNewLaunchMaybeLaunch) {
        int answer = hudRunYesNo(textGetString("netLaunchHostWarn"), 0, -1, 0, 0);
        if (answer == 1) {
            netNewLaunchMaybeLaunch = 0;
            return 0;
        }
        if (answer == 2) {
            netNewLaunchMaybeLaunch = 0;
            hostForcedLaunch = 1;
            hostLaunchMask = 1;
            for (int i = 1; i < netGameLaunchInfo.numPeers; i++) {
                if (launchPeers[i].state == 8)
                    hostLaunchMask |= 1 << i;
            }
            showNetPlayerStatus();
            return 0;
        }
    }
    if (netLaunchExpirationCount > 2700) {
        result = 0;
        goto wait;
    }
    if (hostStartedWithoutMe) {
        result = 0;
        goto wait;
    }
    if (!hostForcedLaunch) {
        currentTime += 1.0f / 60.0f;
        int length = sceInetRecvFrom(cd_004F3E90, lnet_buf, udpLaunchConnection, &in, 0x514, &flags, &from, &port, 0);
        if (length >= 16) {
            for (i = 0; i < netGameLaunchInfo.numPeers; i++) {
                if (in.peer != netGameLaunchInfo.peerIndex && in.peer == launchPeers[i].id)
                    break;
            }
            if (i != netGameLaunchInfo.numPeers) {
                p = &launchPeers[i];
                if (!p->f64 && (port != p->word38 || *(int *)from.ip != *(int *)p->addr1.ip)) {
                    int me = netGameLaunchInfo.peerIndex;
                    if (from.ip[0] == netGameLaunchInfo.addrA[me][3] && from.ip[1] == netGameLaunchInfo.addrA[me][2] &&
                        from.ip[2] == netGameLaunchInfo.addrA[me][1] && from.ip[3] == netGameLaunchInfo.addrA[me][0]) {
                        p->addr1.ip[0] = netGameLaunchInfo.addrB[i][3];
                        p->addr1.ip[1] = netGameLaunchInfo.addrB[i][2];
                        p->addr1.ip[2] = netGameLaunchInfo.addrB[i][1];
                        p->addr1.ip[3] = netGameLaunchInfo.addrB[i][0];
                        p->word38 = 3000;
                    } else if (port != 3000) {
                        // (retail makes no difference for port 3000 either: 0x0012DB38 compares, 0x0012DB40 and 0x0012DB68 do the same)
                        memcpy(&p->addr1, &from, sizeof(from));
                        p->word38 = port;
                    } else {
                        memcpy(&p->addr1, &from, sizeof(from));
                        p->word38 = port;
                    }
                }
                p->unheard = 0;
                switch (in.kind) {
                case 0:
                case 1:
                    if (p->state == 0) {
                        p->about = *(AboutPeer *)in.data;
                        if (p->flags & 1)
                            p->state = 1;
                        else
                            p->state = 5;
                        p->f64 = 1;
                        p->flags &= ~8;
                        p->part = 0;
                        p->since = currentTime;
                        p->xferDone = 0;
                        p->xferTotal = p->about.dataSize + launchPeers[netGameLaunchInfo.peerIndex].about.dataSize;
                    }
                    if (in.kind == 0)
                        peerMsg(1, in.value, &p->addr1, p->word38, &launchPeers[netGameLaunchInfo.peerIndex].about);
                    break;
                case 2:
                    if (p->state == 6) {
                        peerMsg(3, in.value, &p->addr1, p->word38, 0);
                    } else if (p->state == 5) {
                        p->left = in.value;
                        p->flags &= ~6;
                        if (p->left == sizeof(playerEntry)) {
                            p->flags |= 2;
                            p->data = (char *)&playerSpecStorage[i];
                        } else if (p->left == sizeof(PlayerGold)) {
                            p->data = (char *)MC_GetTempPlayerStorage(i);
                            p->flags |= 4;
                        } else {
                            p->data = MC_GetRamSlot(0);
                        }
                        peerMsg(3, in.value, &p->addr1, p->word38, 0);
                        p->since = currentTime;
                        p->state = 6;
                    }
                    break;
                case 3:
                    if (p->state == 2)
                        p->state = 3;
                    break;
                case 4: {
                    int size = length - 12;
                    if (p->state == 6 || p->state == 8 || (p->flags & 1) == 0) {
                        if (p->part != (in.value & 0xFFFF) || (p->state != 6 && !(p->flags & 1)) || p->state == 8) {
                            peerMsg(5, in.value, &p->addr1, p->word38, 0);
                        } else {
                            if ((dataSum(in.data, size) & 0xFFFF) == (unsigned)in.value >> 16) {
                                memcpy(p->data, in.data, size);
                                p->left -= size;
                                p->data += size;
                                p->xferDone += size;
                                p->part++;
                                if (p->left == 0) {
                                    if (p->flags & 1)
                                        p->state = 7;
                                    else
                                        p->state = 1;
                                    p->part = 0;
                                    p->since = currentTime;
                                }
                                peerMsg(5, in.value, &p->addr1, p->word38, 0);
                            }
                        }
                        p->since = currentTime;
                    }
                    break;
                }
                case 5:
                    if (p->state == 4) {
                        p->state = 3;
                        if ((in.value & 0xFFFF) == p->part && in.value == p->sentTag) {
                            p->left -= p->sentLength;
                            p->data += p->sentLength;
                            p->part++;
                            p->xferDone += p->sentLength;
                            if (p->left == 0) {
                                if (p->flags & 1)
                                    p->state = 5;
                                else
                                    p->state = 7;
                                p->part = 0;
                                p->since = currentTime;
                            }
                        }
                    }
                    p->since = currentTime;
                    break;
                case 6: {
                    int n = 0;
                    for (int k = 0; k < netGameLaunchInfo.numPeers; k++) {
                        if (k != netGameLaunchInfo.peerIndex && launchPeers[k].state == 8)
                            n++;
                    }
                    peerMsg(7, n, &p->addr1, p->word38, &launchPeers[netGameLaunchInfo.peerIndex].about);
                    break;
                }
                case 7:
                    if (in.value == netGameLaunchInfo.numPeers - 1)
                        p->flags |= 8;
                    break;
                case 8:
                    if ((in.value >> netGameLaunchInfo.peerIndex) & 1) {
                        hostForcedLaunch = 1;
                        hostLaunchMask = in.value;
                    } else {
                        result = 0;
                        hostStartedWithoutMe = 1;
                        goto wait;
                    }
                    break;
                }
            }
        }

        bool searching = false;
        bool talking = false;
        for (i = 0; i < netGameLaunchInfo.numPeers; i++) {
            if (i == netGameLaunchInfo.peerIndex)
                continue;
            if (launchPeers[i].state == 0)
                searching = true;
            else if (launchPeers[i].state != 8)
                talking = true;
        }
        if (talking)
            netLaunchExpirationCount = 0;
        else if (searching)
            netLaunchExpirationCount++;

        for (i = 0; i < netGameLaunchInfo.numPeers; i++) {
            p = &launchPeers[i];
            if (i == netGameLaunchInfo.peerIndex)
                continue;
            switch (p->state) {
            case 0:
                if (currentTime - lastPingTime > 0.5f) {
                    p->unheard++;
                    peerMsg(0, 0, &p->addr1, p->word38, &launchPeers[netGameLaunchInfo.peerIndex].about);
                    if (p->addr0.b[4] == launchPeers[netGameLaunchInfo.peerIndex].addr0.b[4] && p->addr0.b[5] == launchPeers[netGameLaunchInfo.peerIndex].addr0.b[5] && p->addr0.b[6] == launchPeers[netGameLaunchInfo.peerIndex].addr0.b[6] &&
                        p->addr0.b[7] == launchPeers[netGameLaunchInfo.peerIndex].addr0.b[7])
                        peerMsg(0, 1, &p->addr2, p->word34, &launchPeers[netGameLaunchInfo.peerIndex].about);
                }
                break;
            case 1:
                if (netGameLaunchInfo.flags & 2) {
                    p->left = sizeof(playerEntry);
                    p->data = (char *)playerSelectInfo;
                } else if (netGameLaunchInfo.flags & 4) {
                    p->data = (char *)MC_GetTempPlayerStorage(netGameLaunchInfo.peerIndex);
                    p->left = sizeof(PlayerGold);
                } else {
                    p->left = compressSize;
                    p->data = MC_GetRamSlot(0);
                }
                peerMsg(2, p->left, &p->addr1, p->word38, 0);
                p->state = 2;
                p->since = currentTime;
                launchPeers[netGameLaunchInfo.peerIndex].about.devFail[i] = 0;
                break;
            case 2:
                if (currentTime - p->since > 1.0f) {
                    peerMsg(1, 0, &p->addr1, p->word38, &launchPeers[netGameLaunchInfo.peerIndex].about);
                    p->state = 1;
                    p->since = currentTime;
                }
                break;
            case 3: {
                float most = (float)(unsigned)(p->about.packetSize - 12);
                float rest = (float)p->left;
                p->sentLength = (int)minF(most, rest);
                p->sentTag = peerSendDataMsg(p->data, p->sentLength, p->part, &p->addr1, p->word38);
                p->state = 4;
                p->since = currentTime;
                break;
            }
            case 4:
                if (currentTime - p->since > 1.0f) {
                    launchPeers[netGameLaunchInfo.peerIndex].about.devFail[i]++;
                    p->state = 3;
                }
                break;
            case 7:
                p->state = 8;
                break;
            case 8:
                if (currentTime - lastPingTime > 0.5f) {
                    if (p->unheard > 20) {
                        p->state = 0;
                    } else {
                        p->unheard++;
                        peerMsg(6, 8, &p->addr1, p->word38, &launchPeers[netGameLaunchInfo.peerIndex].about);
                    }
                }
                break;
            }
        }
        if (currentTime - lastPingTime > 0.5f)
            lastPingTime = currentTime;
        for (int i = 0; i < netGameLaunchInfo.numPeers; i++) {
            if (i == netGameLaunchInfo.peerIndex)
                continue;
            if (launchPeers[i].state != 8 || !(launchPeers[i].flags & 8))
                result = 0;
        }
    }
    if (result == 1 || hostForcedLaunch) {
        result = 0;
        if (netLaunchTimer++ >= 120)
            result = 1;
        if (hostForcedLaunch && netGameLaunchInfo.hostIndex == netGameLaunchInfo.peerIndex) {
            for (int i = 1; i < netGameLaunchInfo.numPeers; i++)
                peerMsg(8, hostLaunchMask, &launchPeers[i].addr1, launchPeers[i].word38, 0);
        }
    }
wait:
    if (netLaunchTimer == 0 && !hostForcedLaunch) {
        if (pad.buttons & 0x20)
            netNewLaunchMaybeQuit = 1;
        if (some && (pad.buttons & 0x40))
            netNewLaunchMaybeLaunch = 1;
    }
    showNetPlayerStatus();
done:
    if (result) {
        sceInetClose(cd_004F3E90, lnet_buf, udpLaunchConnection, 10000);
        if (result > 0) {
            for (int i = 0; i < netGameLaunchInfo.numPeers; i++) {
                netGameLaunchInfo.addrA[i][0] = launchPeers[i].addr1.ip[3];
                netGameLaunchInfo.addrA[i][1] = launchPeers[i].addr1.ip[2];
                netGameLaunchInfo.addrA[i][2] = launchPeers[i].addr1.ip[1];
                netGameLaunchInfo.addrA[i][3] = launchPeers[i].addr1.ip[0];
                netGameLaunchInfo.word128[i] = launchPeers[i].word38;
            }
            int n = 1;
            for (int i = 1; i < netGameLaunchInfo.numPeers; i++) {
                if ((hostLaunchMask >> i) & 1) {
                    playerSpecStorage[n] = playerSpecStorage[i];
                    launchPeers[n] = launchPeers[i];
                    launchPeers[n].id = n;
                    for (int k = 0; k < 4; k++)
                        netGameLaunchInfo.addrA[n][k] = netGameLaunchInfo.addrA[i][k];
                    netGameLaunchInfo.word128[n] = netGameLaunchInfo.word128[i];
                    if (netGameLaunchInfo.peerIndex == i)
                        netGameLaunchInfo.peerIndex = n;
                    PlayerGold *to = MC_GetTempPlayerStorage(n);
                    PlayerGold *from = MC_GetTempPlayerStorage(i);
                    MC_ByteCopy(to, from, sizeof(PlayerGold));
                    n++;
                }
            }
            netGameLaunchInfo.numPeers = n;
            bool fresh = false;
            if ((netGameLaunchInfo.flags & 1) && (netGameLaunchInfo.flags & 6))
                fresh = true;
            else if (!(netGameLaunchInfo.flags & 1))
                fresh = (launchPeers[netGameLaunchInfo.hostIndex].flags & 6) != 0;
            if (fresh) {
                for (int i = 0; i < netGameLaunchInfo.numPeers; i++) {
                    if (launchPeers[i].flags & 2)
                        MC_BuildPackedPlayer(playerSpecStorage, i);
                    MC_ConvertTempPlayerToReal(i);
                }
                result = 2;
                gameDifficulty = launchPeers[0].about.difficulty;
            } else {
                MC_NetUnPack();
                for (int i = 1; i < netGameLaunchInfo.numPeers; i++) {
                    if (launchPeers[i].flags & 2)
                        MC_BuildPackedPlayer(playerSpecStorage, i);
                    PlayerBlock *to = (PlayerBlock *)MC_GetRamPlayerPtr(i);
                    *to = *(PlayerBlock *)MC_GetTempPlayerStorage(i);
                }
                MC_SetRamNmPlayers(netGameLaunchInfo.numPeers);
                MC_ReplicateFirstPlayersImportantThings();
            }
            MC_ProtectRamSlot = 0;
            dumpMem(MC_GetRamPlayerPtr(0), 256);
            for (int i = 0; i < netGameLaunchInfo.numPeers; i++) {
                partners[i].ip[3] = netGameLaunchInfo.addrA[i][0];
                partners[i].ip[2] = netGameLaunchInfo.addrA[i][1];
                partners[i].ip[1] = netGameLaunchInfo.addrA[i][2];
                partners[i].ip[0] = netGameLaunchInfo.addrA[i][3];
                partners[i].port = netGameLaunchInfo.word128[i];
                if (i == netGameLaunchInfo.peerIndex)
                    partners[i].isLocal = 1;
                else
                    partners[i].isLocal = 0;
            }
            nmPartners = netGameLaunchInfo.numPeers;
            for (int i = 0; i < 4; i++)
                partners[i].peerFrame = 1;
            for (int i = 0; i < netGameLaunchInfo.numPeers; i++) {
                attackButton[i] = launchPeers[i].about.buttons.w[0];
                spellButton1[i] = launchPeers[i].about.buttons.w[1];
                spellButton2[i] = launchPeers[i].about.buttons.w[2];
                actionButton[i] = launchPeers[i].about.buttons.w[3];
                automapButton[i] = launchPeers[i].about.buttons.w[7];
                blockButton[i] = launchPeers[i].about.buttons.w[4];
                healthPotionButton[i] = launchPeers[i].about.buttons.w[5];
                energyPotionButton[i] = launchPeers[i].about.buttons.w[6];
                weaponToggleButton[i] = launchPeers[i].about.buttons.w[8];
            }
            int setup[16];
            memset(setup, 0, sizeof(setup));
            setup[1] = 3000;
            setup[0] = 0;
            broadcastConnection = sceInetCreate(cd_004F3E90, g_net_buf, setup);
            sceInetOpen(cd_004F3E90, g_net_buf, broadcastConnection, 1000);
        } else {
            for (int i = 0; i < 4; i++)
                memset(&player[i], 0, sizeof(PlayerGold));
        }
        memFree(lnet_buf);
    }
    return result;
}
