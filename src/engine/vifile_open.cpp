// VIFile: opening a file of the disc, and waiting for the drive.
#include "../ptrint.h"
#include "vistring.h"
#include "vifile.h"

extern "C" {
int printf(const char *format, ...);
int sceCdSync(int mode);
int sceCdGetError(void);
int sceCdDiskReady(int mode);
int sceCdRead(unsigned int sector, unsigned int sectors, void *to, sceCdRMode *mode);
}
void VIEEFileDelay(int ticks);
int VICdStreamSync(int mode);
int VICdStreamStatus();
int VICdStreamDiskReady();
int VICdStreamRead(unsigned int sector, unsigned int sectors, void *to, int mode);

int VIFile::Open(const char *name, int newMode)
{
    mode = newMode;
    if (newMode & 1) {
    } else if (newMode & 2) {
    } else if (!(newMode & 4)) {
        return -1;
    }
    char path[256];
    VIString::snprintf(path, sizeof(path), "%s\\%s;1", "", name);
    VIString::strupr(path);
    for (int i = 0; path[i]; i++) {
        if (path[i] == '/')
            path[i] = '\\';
    }
    CDDiskReady(0);
    if (!CDSearchFile(&file, path)) {
        printf("VIEEFile: Unable to locate %s\n", path);
        return -1;
    }
    if (!sIopStream) {
        readMode.trycount = 20;
        readMode.spindlctrl = 1;
        readMode.datapattern = 0;
    }
    printf("VIEEFile: %s opened\n", path);
    handle = 0;
    position = 0;
    BufferClear();
    if (!(mode & 0x40)) {
        bufferMemory = new char[0x8010];
        if (!bufferMemory)
            return -1;
        buffer = (char *)((ptrint)(bufferMemory + 16) & -16);
    }
    atEnd = 0;
    return 0;
}

// A read that failed is begun again as soon as the disc is ready.
int VIFile::CDSync(int wait)
{
    int result;
    if (!sIopStream) {
        result = sceCdSync(wait);
        if (result == 0) {
            while (sceCdGetError() && reading) {
                printf("CDSync: Error %d, restarting previous read\n", sceCdGetError());
                while (sceCdDiskReady(0) != 2) {
                    printf("CDSync: Waiting for disk ready\n");
                    VIEEFileDelay(480);
                }
                sceCdSync(0);
                sceCdRead(sector, sectorCount, readTo, lastMode);
                result = sceCdSync(0);
            }
            reading = 0;
        }
    } else {
        result = VICdStreamSync(wait);
        if (result == 0) {
            while (VICdStreamStatus() && reading) {
                printf("CDSync: Error %d, restarting previous read\n", VICdStreamStatus());
                while (VICdStreamDiskReady() < 0) {
                    printf("CDSync: Waiting for disc ready\n");
                    VIEEFileDelay(480);
                }
                VICdStreamSync(0);
                VICdStreamRead(sector, sectorCount, readTo, 2);
                result = VICdStreamSync(0);
            }
            reading = 0;
        }
    }
    return result;
}
