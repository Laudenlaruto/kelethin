// item::picProcess (main/item), on its own.
#include "../ptrint.h"
#include "gameobject.h"
#include "creature.h"

int cdIsBusy();

// Goes on with the pictures that are read from the disc: puts the one that has come into free blocks of the buffer and asks for the next.
void item::picProcess()
{
    if (!picsToLoad)
        return;
    if (picInProgress >= 0)
        picList[picInProgress].lastUsed = drawFrameNm;
    if (picLoadFinished) {
        int cur = picInProgress;
        picTexture *t = (picTexture *)picList[cur].texture;
        *t = *(picTexture *)picLoadBuffer;
        char *from = picLoadBuffer + FILE_OFFSET(t->data);
        picList[cur].lastUsed = drawFrameNm;
        int left = t->qwc;
        FILE_POINTER(int) *link = 0;
        int n = 0;
        while (left) {
            int part = left < 80 ? left : 79;
            left -= part;
            int i;
            for (;;) {
                for (i = 0; i < 256; i++) {
                    if (!picBuffer[i][0])
                        break;
                }
                if (i != 256)
                    break;
                if (!picKickOneOut()) {
                    for (int k = 0; k < n; k++)
                        picBuffer[picList[cur].blocks[k]][0] = 0;
                    picList[cur].blocks[0] = -1;
                    return;
                }
            }
            picList[cur].blocks[n] = i;
            n++;
            int *block = (int *)picBuffer[i];
            if (link)
                *link = block;
            else
                t->firstBlock = block;          // PC64: a chain for the DMA; picBuffer must lie in the block at gameMemory
            if (!left)
                block[0] = part | 0x60000000;
            else
                block[0] = part | 0x20000000;
            link = (FILE_POINTER(int) *)&block[1];
            memcpy(&block[4], from, part * 16);
            from += part * 16;
        }
        picList[cur].blocks[n] = -1;
        t->data = 0;
        t->flags = -0x5805;
        picInProgress = -1000000;
        picLoadFinished = 0;
    }
    if (cdIsBusy())
        return;
    picsToLoad = 0;
    for (int i = 0; i < 64; i++) {
        if (picList[i].name[0] && picList[i].blocks[0] == -1) {
            pic *p = picFind(picList[i].name);
            if (!p) {
                picList[i].blocks[0] = -2;
                continue;
            }
            cdLoadAsync("piccache.dat", picLoadBuffer, &picLoadFinished, p->size << 11, p->offset << 11);
            picsToLoad = 1;
            picInProgress = i;
            picList[i].lastUsed = drawFrameNm;
            break;
        }
    }
}
