// netSendPacket (main/GameObject), on its own.
#define NETPARTNER_LINK
#include "../ptrint.h"
#include "net.h"

struct NetPacket {
    int kind;
    unsigned char data[500];
};

// Sends `length` bytes to a computer.
inline void sendTo(unsigned char *ip, int port, void *data, int length)
{
    sceInetAddress to;
    broadcastConnectionFlags = 0;
    memset(&to, 0, sizeof(to));
    for (int i = 0; i < 4; i++)
        to.ip[i] = ip[i];
    sceInetSendTo(cd_004F3E90, g_net_buf, broadcastConnection, data, length, 0, &to, port, 1000);
}

// Sends a packet to the partners whose bits are set in `mask`; for one on this computer its handler is called.
void netSendPacket(int type, int mask, unsigned char *data, int length)
{
    if (netNetworkMode) {
        NetPacket packet;
        packet.kind = type + 0xBD44;
        memcpy(packet.data, data, length);
        for (int i = 0; i < nmPartners; i++) {
            if (!((mask >> i) & 1))
                continue;
            if (partners[i].link.isLocal) {
                if (pktHandler[type])
                    pktHandler[type](packet.data, length);
            } else if (!partners[i].link.disconnected) {
                sendTo(partners[i].ip, partners[i].port, &packet, length + 4);
            }
        }
    }
}
