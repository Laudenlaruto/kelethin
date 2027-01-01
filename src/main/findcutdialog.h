// The cutscene player (unit main/findCutDialog).
#ifndef FINDCUTDIALOG_H
#define FINDCUTDIALOG_H
#include "creature.h"

// A cutscene animation file loaded for the scene (two of them): its memory block and size.
struct CutAnim {
    void *data;                 // 0x00
    int size;                   // 0x04
};

extern CutAnim anim_00790F60[2];
extern signed char cutMode;
extern char cutSkipMode;
extern char animationLoading;
extern char thereIsACutPlayer;
extern int engineScissory1;
extern int engineScissory2;
extern int engineScreenSlide;

void cutRunFrameTask(void);
void cutDrawFrame(void);
void engineRemoveTask(void (*task)(void));
void worldSetFarClip(float far);
void worldSetFrustum(float a, float b, float c, float d);
void lightGlobalCharLightScale(float scale);
void cutClear(void);

// A cutscene description, as far as the code decompiled so far reads it.
struct _cutscene {
#ifdef CUT_SCENE_FIELDS              // cutinitscene.cpp
    int flags;                  // 0x00: bit 0 = placed, 1 = the camera's place is put in front, 2 = and behind, 3 = the monsters go away, 4 = the picture slides
    int actionsAt;              // 0x04: offsets of the tables
    int numActions;             // 0x08
    int actorsAt;               // 0x0C
    int numActors;              // 0x10
    char pad14[0x70 - 0x14];
#else
    unsigned int flags;         // 0x00: bit 1 = the scene brings no loading screen
    char pad04[0x6C];
#endif
    int charLightScale;         // 0x70: the characters' light scale, in percent
#ifdef CUT_SCENE_FIELDS
    char music[1];              // 0x74: the name of the piece of music it starts with
#endif
};

// An entry of the dialog animation directory (0x50 bytes): the entries are in the file's order, the last one has no name.
struct DlgDirEntry {
    char name[0x40];            // 0x00
    int offset;                 // 0x40: where the animation starts in the file (the next entry's offset ends it)
    int pad44[3];
};

extern _cutscene *cutCurrentScene;
extern char cutInit;
extern char cutPlayMode;
extern char hudNoDraw;
extern float cutTime;
extern Creature *dialogActor;       // the actor whose animation follows the dialog's sound
extern int displayActionPos;
#ifdef CUT_SCENE_FIELDS
extern float displayCutPos;         // the time of the last cut
#else
extern int displayCutPos;
#endif
extern int displayFrame;
extern int musicSize;
extern int frontEndRunning;
extern int netWeSentReady;
extern int netNmReady;
extern int gameControlPaused;
extern char cutSceneName[];
void coreStartLoading(void);
void gameNetKick(int a);
void engineAddTask(void (*task)(void), int priority, char *name, int flags);
void cutStartScene(_cutscene *scene, char *name);

// One step of a scene's action list (0x14 bytes).
struct Action {
    float time;                 // 0x00: when it runs
#ifdef CUT_SCENE_FIELDS
    short id;                   // 0x04
    short sub;                  // 0x06
#else
    union {
        int type;               // 0x04: 0x3FF9D = wait for the other players
        struct {
            short id;           // 0x04: -99 = start of a dialog line (sub 0) or the wait for the other players (sub 3)
            short sub;          // 0x06
        };
    };
#endif
    int args[3];                // 0x08
};

// A scene actor (0x2C bytes).
struct CutActor {
    FILE_POINTER(GameObject) object;    // 0x00
#ifdef CUT_SCENE_FIELDS
    FILE_POINTER(char *) tags;  // 0x04: the object's
    char name[0x14];            // 0x08
    Point3 pos;                 // 0x1C
    short heading;              // 0x28
    char state;                 // 0x2A: the frame slot a creature gets
#else
    int pad04;
    char name[0x23];            // 0x08: "Player" for the actors standing in for the players
#endif
    char created;               // 0x2B: the scene made the object (it is deleted at the end), else it is only released
};

extern CutActor *actor;
extern Action *action;
extern int nmActors;
extern int nmActions;
extern int cutMsgHandler;
extern char *dialogPacket;              // the scene's dialog nodes (0x448 bytes each, the animation name at +0x31)
extern DlgDirEntry *dlgDir;
extern int displayDialogPos;
extern int animationLoadPos;
extern float myFOV;
extern short myRoll;
extern short myPitch;
extern short myYaw;
extern Point3 cutCameraPos;
extern int flags;
extern int engineDisplayDisable;
extern char coreLoadingScreenRunning;
extern int coreLoading;
extern int nmPlayers;
extern char netNetworkMode;
void setCamera(float time);
void cutStop(void);
void executeAction(Action *a);
float advanceFrame(float time);

#endif
