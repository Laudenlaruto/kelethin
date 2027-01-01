// generateSortedListAndInfoHeaders (unit main/generateSortedListAndInfoHeaders): orders the card's slot saves by date (newest
#include "../ptrint.h"
#include "sdk.h"
struct playerStruct;
extern sceMcTblGetDir MCA_DirContents[];
extern sceMcTblGetDir sortedDir[];
extern char slotInfoHeaders[][0x70];
extern int sortedPlayerRace[][4];
extern int sortedDirCount;
extern int MCA_LastDirCount;

extern "C" char *strstr(const char *a, const char *b);
int moreRecent(int a, int b);
void MCA_Cmd(int a, ptrint b, int c, ptrint d);
void loadPlayerInfo(int n, int *words, playerStruct *players);

// Loads the information header of each saved game in the order of the sorted directory.
void generateSortedListAndInfoHeaders(void)
{
    int order[64];
    int count = 0;
    int i, j, k;

    for (i = 0; i < MCA_LastDirCount; i++) {
        if (strstr(MCA_DirContents[i].name, "slot")) {
            for (j = 0; j < count && !moreRecent(i, order[j]); j++)
                ;
            for (k = count; k > j; k--)
                order[k] = order[k - 1];
            order[j] = i;
            count++;
        }
    }
    if (count > 10)
        count = 10;
    for (i = 0; i < count; i++) {
        sortedDir[i] = MCA_DirContents[order[i]];
        MCA_Cmd(0, (ptrint)sortedDir[i].name, 1, 0);
        MCA_Cmd(3, (ptrint)slotInfoHeaders[i], 0x70, 0);
        loadPlayerInfo(2, sortedPlayerRace[i], 0);
        MCA_Cmd(1, 0, 0, 0);
    }
    sortedDirCount = count;
}
