// The settings of a network connection as the memory card has them (libezcnf), and the list the windows choose from.
#ifndef VINETCONFIG_H
#define VINETCONFIG_H

struct ezNetCnfCombination {
    int used;                   // 0x00
    int type;                   // 0x04
    char name[32];              // 0x08
    char interfaceName[32];     // 0x28
    char deviceName[32];        // 0x48
};

struct ezNetCnfCombinationList {
    int count;                  // 0x000
    int unknown4[158];
};

// Of libezctl.
struct ezNetCtlStatus {
    int unknown0[3];
    int state;                  // 0x0C: 3 when it is up
    char message[256];          // 0x10
};

class VINetConfig {
public:
    int number;                 // 0x000
    char interfaceName[256];    // 0x004
    char deviceName[256];       // 0x104
    ezNetCnfCombination combination;    // 0x204
};

#endif
