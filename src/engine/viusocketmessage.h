// A message between the game and the thread of a socket (VIUSocketEx in drdptypes.h).
#ifndef VIUSOCKETMESSAGE_H
#define VIUSOCKETMESSAGE_H

#include "linkedlist.h"
#include "sceinet.h"

struct VIUSocketMessage : public lnode {
    char data[2048];            // 0x008
    int size;                   // 0x808
    sceInetAddress address;     // 0x80C
    int port;                   // 0x81C
    int flags;                  // 0x820
};

#endif
