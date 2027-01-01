// The HUD (unit main/hudMsgCallback), as far as the code decompiled so far reads it.
#ifndef HUD_H
#define HUD_H

// A gold amount flying from where it dropped to the player's gold counter.
struct GoldNumber {             // 0x24 bytes each
    Point3 pos;                 // 0x00: on the screen
    Point3 vel;                 // 0x0C: what it moves by every frame
    int frame;                  // 0x18: frameNm when it was created
    int amount;                 // 0x1C: 0 = the slot is free
    char player;                // 0x20: who it goes to
    char flag21;                // 0x21: set when the drop is off screen
    char pad22[2];
};

extern GoldNumber goldNumber[8];
extern int countUp[4];          // per player: gold being added to the counter a bit at a time
extern int goldAlpha[4];
extern int playerGettinIt[4];

void HUDRunFrame(void);
void HUDDrawFrame(void);

#endif
