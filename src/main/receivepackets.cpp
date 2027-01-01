// receivePackets (main/GameObject), on its own.
#define NETPARTNER_LINK
#include "../ptrint.h"
#include "net.h"

inline int larger(int a, int b) { return a > b ? a : b; }

// The number of the `n`th player on this computer, -1 for none (as netGetLocalPlayerNm).
inline int localPlayer(int n)
{
    if (!netNetworkMode)
        return n;
    for (int i = 0; i < nmPartners; i++) {
        if (partners[i].link.isLocal && n-- == 0)
            return i;
    }
    return -1;
}

// Takes in what came over the net: packets go to their handlers, states of the controllers to receiveControlPacket, and there is word of who was thrown out.
void receivePackets()
{
    localPlayer(0);
    unsigned char buf[2000];
    char from[16], to[16];
    for (;;) {
        int *packet = (int *)(((ptrint)buf + 15) & ~15);
        broadcastConnectionFlags = 0;
        int length = sceInetRecvFrom(cd_004F3E90, g_net_buf, broadcastConnection, packet, 1984, &broadcastConnectionFlags, from, to, 0);
        if (length < 0)
            break;
        int kind = packet[0];
        unsigned type = kind - 0xBD44;
        if (type < 4) {
            if (pktHandler[type])
                pktHandler[type]((unsigned char *)(packet + 1), length - 4);
            continue;
        }
        switch (kind) {
        case 0xBD41: {
            int mask = packet[1];
            for (int i = 0; i < nmPartners; i++) {
                if ((mask >> i) & 1) {
                    partners[i].link.kicked = 1;
                    partners[i].link.kickFrame = -1;
                }
            }
            for (int i = 0; i < nmPartners; i++) {
                if (partners[i].link.isLocal)
                    continue;
                if (partners[i].link.disconnected)
                    continue;
                if (partners[i].link.kicked) {
                    NetPartner *p = &partners[i];
                    CCompress c;
                    sendControlPacket(0, larger(0, p->lastFrame - 40), p->lastFrame, 0xBD42, i, c, true);
                }
            }
            break;
        }
        case 0xBD42:
            receiveControlPacket(packet, length, true);
            break;
        case 0xBD3F:
            receiveControlPacket(packet, length, false);
            break;
        case 0xBD43:
            if (!netKickedOut)
                netKickedOut = 1;
            break;
        }
    }
}
