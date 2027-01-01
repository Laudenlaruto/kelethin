// The file of a film: opening it on the disc or on the host, and reading it. (The film player itself: pssplay.c.)

// libcdvd
struct sceCdlFILE {
    unsigned int lsn;           // 0x00
    unsigned int size;          // 0x04
    char name[16];              // 0x08
    unsigned char date[8];      // 0x18
    unsigned int flag;          // 0x20
};

struct sceCdRMode {
    unsigned char trycount;     // 0x00
    unsigned char spindlctrl;   // 0x01
    unsigned char datapattern;  // 0x02
    unsigned char pad;          // 0x03
};

struct StrFile {
    int isOnCD;                 // 0x00
    int size;                   // 0x04
    struct sceCdlFILE file;            // 0x08
    void *iopBuf;               // 0x2C
    int fd;                     // 0x30
};

#define STMNBLK 0
#define IOP_BUFFER_SIZE (80 * 2048 + 16)

extern struct StrFile infile;
extern const char _ctype_[];

int printf(const char *format, ...);
int sprintf(char *to, const char *format, ...);
char *index(const char *text, int c);
int strcmp(const char *a, const char *b);
char *strcpy(char *to, const char *from);
char *strncpy(char *to, const char *from, __SIZE_TYPE__ size);
__SIZE_TYPE__ strlen(const char *text);
int sceCdInit(int mode);
int sceCdMmode(int media);
int sceCdDiskReady(int mode);
int sceCdStInit(unsigned int sectors, unsigned int banks, unsigned int buffer);
int sceCdStStart(unsigned int sector, struct sceCdRMode *mode);
int sceCdSearchFile(struct sceCdlFILE *file, const char *name);
void *sceSifAllocIopHeap(unsigned int size);
int sceOpen(const char *name, int flags);
int sceClose(int fd);
int sceLseek(int fd, int offset, int whence);
extern int isStrFileInit;
extern int nonBlockReadReq;

int sceCdStRead(unsigned int sectors, unsigned int *buffer, unsigned int mode, unsigned int *error);
int sceRead(int fd, void *buffer, int size);
int sceIoctl(int fd, int request, void *argument);

static inline int isBusy(int fd)
{
    int busy;
    sceIoctl(fd, 1, &busy);
    return busy;
}

static inline int upper(int c)
{
    return (_ctype_ + 1)[c] & 2 ? c - 'a' + 'A' : c;
}

int strFileOpen(const char *name)
{
    char path[256];
    char device[64];
    char *file = index(name, ':');
    if (file) {
        int length = file - name;
        strncpy(device, name, length);
        device[length] = 0;
        file++;
        if (!strcmp(device, "cdrom0")) {
            int i;
            int size = strlen(file);
            infile.isOnCD = 1;
            for (i = 0; i < size; i++) {
                if (file[i] == '/')
                    file[i] = '\\';
                file[i] = upper(file[i]);
            }
            sprintf(path, "%s%s", file, index(name, ';') ? "" : ";1");
        } else {
            infile.isOnCD = 0;
            sprintf(path, "%s:%s", device, file);
        }
    } else {
        strcpy(device, "host0");
        infile.isOnCD = 0;
        sprintf(path, "%s:%s", device, name);
    }
    printf("file: %s\n", path);
    if (infile.isOnCD) {
        struct sceCdRMode mode;
        if (!isStrFileInit) {
            sceCdInit(0);
            sceCdMmode(2);
            sceCdDiskReady(0);
            isStrFileInit = 1;
        }
        infile.iopBuf = sceSifAllocIopHeap(IOP_BUFFER_SIZE);
#ifndef FAYDARK_PC              // PC64: the disc's stream goes through memory of the IOP
        sceCdStInit(80, 5, ((unsigned int)infile.iopBuf + 15) / 16 * 16);
#endif
        if (!sceCdSearchFile(&infile.file, path)) {
            printf("Cannot open '%s'(sceCdSearchFile)\n", path);
            return 0;
        }
        infile.size = infile.file.size;
        mode.trycount = 0;
        mode.spindlctrl = 0;
        mode.datapattern = 0;
        sceCdStStart(infile.file.lsn, &mode);
    } else {
        infile.fd = sceOpen(path, 0x8001);
        while (isBusy(infile.fd) == 1)
            ;
        if (infile.fd < 0) {
            printf("Cannot open '%s'(sceOpen)\n", path);
            return 0;
        }
        infile.size = sceLseek(infile.fd, 0, 2);
        if (infile.size < 0) {
            printf("sceLseek() fails (%s): %d\n", path, infile.size);
            sceClose(infile.fd);
            return 0;
        }
        if (sceLseek(infile.fd, 0, 0) < 0) {
            printf("sceLseek() fails (%s)\n", path);
            sceClose(infile.fd);
            return 0;
        }
        nonBlockReadReq = 0;
    }
    return 1;
}

int strFileRead(void *buffer, int size)
{
    int done;
    unsigned int error;
    int busy;
    if (infile.isOnCD) {
        done = sceCdStRead(size >> 11, (unsigned int *)buffer, STMNBLK, &error) << 11;
    } else {
        if (!nonBlockReadReq) {
            sceRead(infile.fd, buffer, size);
            nonBlockReadReq = 1;
        }
        sceIoctl(infile.fd, 1, &busy);
        done = 0;
        if (!busy) {
            nonBlockReadReq = 0;
            done = size;
        }
    }
    return done;
}
