// VIMoviePlay: a film from the disc.

extern "C" {
int sprintf(char *text, const char *format, ...);
int strFileOpen(const char *name);
int strFileRead(void *buffer, int size);
int strFileClose();
void playPss(int (*read)(void *, int), char *work, int (*stop)());
extern char sResources[];
}

int VIMoviePlay(const char *name, int (*stop)())
{
    char path[256];
    sprintf(path, "cdrom0:\\%s;1", name);
    if (!strFileOpen(path))
        return -1;
    playPss(strFileRead, sResources, stop);
    strFileClose();
    return 0;
}
