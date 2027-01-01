// The clock of the console (libcdvd.h of Sony's library).
#ifndef SCECD_H
#define SCECD_H

struct sceCdCLOCK {
    unsigned char stat;         // 0x00
    unsigned char second;       // 0x01: this and the others as two decimal digits
    unsigned char minute;       // 0x02
    unsigned char hour;         // 0x03
    unsigned char pad;          // 0x04
    unsigned char day;          // 0x05
    unsigned char month;        // 0x06
    unsigned char year;         // 0x07
};

extern "C" int sceCdReadClock(sceCdCLOCK *clock);

#endif
