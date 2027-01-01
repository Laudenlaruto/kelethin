// The start-up code of the unit that begins with engineLastAITime. It is empty: the unit's globals of a type of their own have constructors that do nothing.
#define PACKET_BUILDER
#include "light.h"

int engineLastAITime = 0;

#ifndef FAYDARK_PC
extern Packet frameStatePacket;
Packet frameStatePacket;
#else
extern char frameStatePacket[];
char frameStatePacket[0x600] __attribute__((aligned(64)));      // as much room as the original has there: frameStartPacket() fills it
#endif
