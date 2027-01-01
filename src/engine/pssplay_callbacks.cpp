// The end of the film's file. (The film player itself: pssplay.c.)

struct StrFile {
    int isOnCD;                 // 0x00
    char pad4[40];
    void *iopBuf;               // 0x2C
    int fd;                     // 0x30
};

extern "C" {
extern StrFile infile;
int sceCdStStop();
int sceSifFreeIopHeap(void *p);
int sceClose(int fd);

int strFileClose()
{
    StrFile *file = &infile;
    if (file->isOnCD) {
        sceCdStStop();
        sceSifFreeIopHeap(file->iopBuf);
    } else {
        sceClose(file->fd);
    }
    return 1;
}
}
