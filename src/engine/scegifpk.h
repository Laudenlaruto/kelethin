// A packet for the graphics chip that Sony's library puts together (libpkt.h).
#ifndef SCEGIFPK_H
#define SCEGIFPK_H

struct sceGifPacket {
    void *current;              // 0x00
    void *base;                 // 0x04
    int unknown8[2];
};

#endif
