// One transfer to the memory of the IOP (sifdev.h of Sony's library).
#ifndef SIFDMA_H
#define SIFDMA_H

struct sceSifDmaData {
    void *data;                 // 0x00: here
    void *address;              // 0x04: there
    int size;                   // 0x08
    int mode;                   // 0x0C
};

#endif
