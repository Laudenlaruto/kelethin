// The network game that is being started: what the launch screen and the lobby program (launchSRS) tell each other. Apart from net.h for files that cannot have
// creature.h.
#ifndef LAUNCHINFO_H
#define LAUNCHINFO_H

struct LaunchInfo {             // 0x148 bytes
    char flags;                 // 0x00: 1 = host, 2/4 = joining
    char pad001[3];
    signed char numPeers;       // 0x04
    signed char hostIndex;      // 0x05
    signed char peerIndex;      // 0x06
    char title[0x80];           // 0x07: the level's name, and the difficulty
    char hostName[0x40];        // 0x87
    char hostRace[0x40];        // 0xC7: the name of a text
    unsigned char addrA[4][4];  // 0x107: per peer, the address bytes in reverse order
    unsigned char addrB[4][4];  // 0x117
    unsigned char hostLevel;    // 0x127
    int word128[4];             // 0x128: per peer, the port that belongs to addrA
    int word138[4];             // 0x138: and to addrB
};
extern LaunchInfo netGameLaunchInfo;

#endif
