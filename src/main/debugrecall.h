// The debug menus (unit main/debugRecall).
#ifndef DEBUGRECALL_H
#define DEBUGRECALL_H

// One line of a debug menu (16 bytes); a menu ends with a line without name.
struct Menu {
    char *name;                 // 0x00
    int color;                  // 0x04: text colour index; menuRun also reads it as the line's kind (1 int, 2 float, 3 on/off,
                                //       4 slider, 5 not selectable); in the terminating line: the selected line (low byte)
                                //       and the previous one (the next byte)
    int *value;                 // 0x08: what the line edits
    int flags;                  // 0x0C: bit 0 = not selectable
};

int MC_NameToAct(char *name);
void colorLevelNames(Menu *menu);

extern Menu mainMenu[];
extern Menu superMainMenu[];
extern Menu raceMainMenu[];
extern Menu *menu_004842D4;             // the menu being shown
extern int menuNm_004842D0;             // its selected line
extern int menuPlayerNm;                // the player who opened it
extern char useRaceMenu;                // the level is the race level
extern char waitNetExitCount;
extern char hudNetWaiting;
extern int coreLoading;
extern char recallOn;
extern char cutMode;
int MC_Busy(void);
void menuSetPos(Menu *menu, int line);
void coreInterfaceFlare(int a);
int gameMaybeSaveConfig(int a, int b);
int gameIsPaused(void);
int jumpGateJumping(void);
int DLG_Active(void);
void debugCheckForPauseMenuStart(void);

#endif
