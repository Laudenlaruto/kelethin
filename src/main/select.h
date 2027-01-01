// The character selection screen (unit main/playerSelectionStart): what each player chose and the characters on show.
#ifndef SELECT_H
#define SELECT_H

struct _texture;

struct SelectInfo {             // 0x29 bytes: what a player chose
    char name[0x20];
    signed char target;         // 0x20: which of the ten characters
    signed char hair;           // 0x21
    signed char hairColor;      // 0x22
    signed char skin;           // 0x23
    signed char beard;          // 0x24
    char extra[4];
};
extern SelectInfo playerSelectInfo[];

struct SelectTarget {
    char *name;
    char *className;            // 0x04: text name of the race and class
    char *f08;
    char *sexName;              // 0x0C
    signed char cls;            // 0x10
    signed char armor;          // 0x11: 4 for the cloth set, else leather
    signed char bald;           // 0x12: "no hair" is one of the styles
    char sliders;               // 0x13: 1 when the beard can be chosen too
    char *gloves;               // 0x14: name of the fourth body part
    char skins;                 // 0x18: how many of each there are
    char hairs;                 // 0x19
    char hairColors;            // 0x1A
    char beards;                // 0x1B
    long long *hair[8];     // chunk masks of the hair styles
    long long *beard[8];
    long long *chestVif;        // 0x5C
    long long *legsVif;
    long long *bootsVif;
    long long *glovesVif;
    _texture *hairTex[8][8];    // per hair style and colour
    _texture *beardTex[8][8];
    _texture *chestTex;         // 0x26C
    _texture *legsTex;
    _texture *bootsTex;
    _texture *glovesTex;
};
extern SelectTarget targets[];

#endif
