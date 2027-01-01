// VIMoviePlay.

extern "C" {
int sprintf(char *, const char *, ...);
int strFileOpen(const char *);
void strFileClose();
void strFileRead();
}

struct VIMovieResources;
extern int sResources[];
void playPss(void (*read)(), int *resources, int (**callback)(void));

int VIMoviePlay(const char *name, int (**callback)(void))
{
    char path[0x100];
    sprintf(path, "cdrom0:\\%s;1", name);
    if (!strFileOpen(path))
        return -1;
    playPss(strFileRead, sResources, callback);
    strFileClose();
    return 0;
}
