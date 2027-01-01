// main/Player's playerPlaySound, in a file of its own: in player.cpp it would change how the address of player[] is made in other functions.
#include "net.h"
#include "item.h"
#include "player.h"
#include "pad.h"

extern "C" char *strstr(const char *s, const char *sub);
extern "C" int strcmp(const char *a, const char *b);
extern "C" int sprintf(char *dst, const char *fmt, ...);
extern char levelName[];
extern char interfaceOn;
extern char cutMode;
int netPlayerIsLocal(int p);
int soundReallyAllFlags(int n);
void soundStartGlobalDialogStream(int stream, char *name, int volume);
void soundStartGlobalDialogStreamRandom(int stream, char *name, int volume);

// One step of the shared random number generator.
static inline unsigned int eRandStep()
{
    eRandState = eRandState * 0x19660D + 0x3C6EF35F;
    return eRandState >> 16;
}

// Lets player `slot` say something: 0-9 are lines spoken in play, kept quiet while another dialog line is heard; 2 is the remark on
// the place, by the name of the world. The files are named by race and sex and a number, often one of a few at random.
void playerPlaySound(int slot, int sound)
{
    if (!netPlayerIsLocal(slot) || cutMode || (!netNetworkMode && interfaceOn))
        return;
    int race = player[slot].texIndex;
    if (sound < 10 && (soundReallyAllFlags(2) & 0x20))
        return;
    if (player[slot].hp <= 0.0f)
        return;
    char name[0x40];
    char *prefix[10] = {"bwm", "bwf", "erm", "erf", "ecm", "ecf", "ewm", "ewf", "esm", "esf"};
    switch (sound) {
    case 1:
        sprintf(name, "%s%03d", prefix[race], eRandStep() % 3 + 11);
        soundStartGlobalDialogStreamRandom(2, name, 36);
        break;
    case 0:
        sprintf(name, "%s001", prefix[race]);
        soundStartGlobalDialogStreamRandom(2, name, 36);
        break;
    case 3:
        sprintf(name, "%s014", prefix[race]);
        soundStartGlobalDialogStreamRandom(2, name, 36);
        break;
    case 4:
        sprintf(name, "%s018", prefix[race]);
        soundStartGlobalDialogStreamRandom(2, name, 36);
        break;
    case 5:
        sprintf(name, "%s019", prefix[race]);
        soundStartGlobalDialogStreamRandom(2, name, 36);
        break;
    case 9:
        sprintf(name, "%s%03d", prefix[race], eRandStep() % 2 + 35);
        soundStartGlobalDialogStreamRandom(2, name, 36);
        break;
    case 8:
        sprintf(name, "%s%03d", prefix[race], eRandStep() % 2 + 41);
        soundStartGlobalDialogStreamRandom(2, name, 36);
        break;
    case 7:
        sprintf(name, "%s043", prefix[race]);
        soundStartGlobalDialogStreamRandom(2, name, 36);
        break;
    case 2: {
        char *level = levelName + 0x51;
        if (!strcmp(level, "kelethin")) {
            sprintf(name, "%s%03d.vag", prefix[race], eRandStep() % 3 + 45);
            soundStartGlobalDialogStream(2, name, 36);
        } else if (!strcmp(level, "faydark1")) {
            sprintf(name, "%s%03d.vag", prefix[race], 48);
            soundStartGlobalDialogStream(2, name, 36);
        } else if (!strcmp(level, "faydark2")) {
            sprintf(name, "%s%03d.vag", prefix[race], eRandStep() % 2 + 49);
            soundStartGlobalDialogStream(2, name, 36);
        } else if (!strcmp(level, "faydark3")) {
            sprintf(name, "%s%03d.vag", prefix[race], eRandStep() % 3 + 51);
            soundStartGlobalDialogStream(2, name, 36);
        } else if (strstr(level, "goblin")) {
            sprintf(name, "%s%03d.vag", prefix[race], eRandStep() % 3 + 112);
            soundStartGlobalDialogStream(2, name, 36);
        } else if (!strcmp(level, "orccave1")) {
            sprintf(name, "%s%03d.vag", prefix[race], 54);
            soundStartGlobalDialogStream(2, name, 36);
        } else if (!strcmp(level, "orccave2")) {
            sprintf(name, "%s%03d.vag", prefix[race], 55);
            soundStartGlobalDialogStream(2, name, 36);
        } else if (!strcmp(level, "orccave3")) {
            sprintf(name, "%s%03d.vag", prefix[race], 56);
            soundStartGlobalDialogStream(2, name, 36);
        } else if (strstr(level, "ruinint")) {
            sprintf(name, "%s%03d.vag", prefix[race], eRandStep() % 3 + 57);
            soundStartGlobalDialogStream(2, name, 36);
        } else if (!strcmp(level, "gnomehub")) {
            sprintf(name, "%s%03d.vag", prefix[race], eRandStep() % 3 + 61);
            soundStartGlobalDialogStream(2, name, 36);
        } else if (strstr(level, "anthill")) {
            sprintf(name, "%s%03d.vag", prefix[race], eRandStep() % 3 + 64);
            soundStartGlobalDialogStream(2, name, 36);
        } else if (strstr(level, "lava")) {
            sprintf(name, "%s%03d.vag", prefix[race], eRandStep() % 3 + 67);
            soundStartGlobalDialogStream(2, name, 36);
        } else if (strstr(level, "battle")) {
            sprintf(name, "%s%03d.vag", prefix[race], eRandStep() % 3 + 70);
            soundStartGlobalDialogStream(2, name, 36);
        } else if (strstr(level, "gothic")) {
            sprintf(name, "%s%03d.vag", prefix[race], eRandStep() % 3 + 73);
            soundStartGlobalDialogStream(2, name, 36);
        } else if (strstr(level, "nas")) {
            sprintf(name, "%s%03d.vag", prefix[race], eRandStep() % 3 + 73);
            soundStartGlobalDialogStream(2, name, 36);
        } else if (!strcmp(level, "beachhub")) {
            sprintf(name, "%s%03d.vag", prefix[race], eRandStep() % 3 + 79);
            soundStartGlobalDialogStream(2, name, 36);
        } else if (!strcmp(level, "des1")) {
            sprintf(name, "%s%03d.vag", prefix[race], eRandStep() % 3 + 85);
            soundStartGlobalDialogStream(2, name, 36);
        } else if (!strcmp(level, "des2")) {
            sprintf(name, "%s%03d.vag", prefix[race], eRandStep() % 3 + 85);
            soundStartGlobalDialogStream(2, name, 36);
        } else if (strstr(level, "grass")) {
            sprintf(name, "%s%03d.vag", prefix[race], eRandStep() % 3 + 88);
            soundStartGlobalDialogStream(2, name, 36);
        } else if (strstr(level, "cloud")) {
            sprintf(name, "%s%03d.vag", prefix[race], eRandStep() % 3 + 91);
            soundStartGlobalDialogStream(2, name, 36);
        } else if (strstr(level, "oce")) {
            sprintf(name, "%s%03d.vag", prefix[race], eRandStep() % 3 + 97);
            soundStartGlobalDialogStream(2, name, 36);
        } else if (!strcmp(level, "desert")) {
            sprintf(name, "%s%03d.vag", prefix[race], eRandStep() % 3 + 100);
            soundStartGlobalDialogStream(2, name, 36);
        } else if (!strcmp(level, "bronzeht")) {
            sprintf(name, "%s%03d.vag", prefix[race], eRandStep() % 3 + 103);
            soundStartGlobalDialogStream(2, name, 36);
        } else if (strstr(level, "island2")) {
            sprintf(name, "%s%03d.vag", prefix[race], eRandStep() % 3 + 106);
            soundStartGlobalDialogStream(2, name, 36);
        } else if (strstr(level, "kerriel")) {
            sprintf(name, "%s%03d.vag", prefix[race], eRandStep() % 3 + 106);
            soundStartGlobalDialogStream(2, name, 36);
        } else if (strstr(level, "islcave")) {
            sprintf(name, "%s%03d.vag", prefix[race], eRandStep() % 3 + 106);
            soundStartGlobalDialogStream(2, name, 36);
        } else if (!strcmp(level, "frozesea")) {
            sprintf(name, "%s%03d.vag", prefix[race], eRandStep() % 3 + 109);
            soundStartGlobalDialogStream(2, name, 36);
        } else if (!strcmp(level, "arena1")) {
            sprintf(name, "%s%03d.vag", prefix[race], eRandStep() % 3 + 118);
            soundStartGlobalDialogStream(2, name, 36);
        } else if (strstr(level, "garden")) {
            sprintf(name, "%s%03d.vag", prefix[race], eRandStep() % 3 + 124);
            soundStartGlobalDialogStream(2, name, 36);
        } else if (!strcmp(level, "airhub")) {
            sprintf(name, "%s%03d.vag", prefix[race], eRandStep() % 3 + 127);
            soundStartGlobalDialogStream(2, name, 36);
        } else if (!strcmp(level, "hate1")) {
            sprintf(name, "%s%03d.vag", prefix[race], 130);
            soundStartGlobalDialogStream(2, name, 36);
        } else if (!strcmp(level, "hate2")) {
            sprintf(name, "%s%03d.vag", prefix[race], 131);
            soundStartGlobalDialogStream(2, name, 36);
        } else if (!strcmp(level, "hate3")) {
            sprintf(name, "%s%03d.vag", prefix[race], 132);
            soundStartGlobalDialogStream(2, name, 36);
        } else if (!strcmp(level, "hate4")) {
            sprintf(name, "%s%03d.vag", prefix[race], eRandStep() % 3 + 133);
            soundStartGlobalDialogStream(2, name, 36);
        }
        break;
    }
    }
}
