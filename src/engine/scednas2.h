// The library that asks Sony whether the disc is genuine (DNAS), as far as it is used here.
#ifndef SCEDNAS2_H
#define SCEDNAS2_H

struct sceDNAS2Status {
    int code;                   // 0x00: 5, 8 done, 6, 7 failed
    int sub_code;               // 0x04
    int progress;               // 0x08
    int unknownC;
};

#endif
