// VILauncher and the network: loading modules of the IOP.
#include "vilauncher.h"
#include "vistring.h"

extern "C" {
int printf(const char *format, ...);
int sprintf(char *text, const char *format, ...);
int sceSifLoadModule(const char *name, int size, const char *arguments);
}

#define SCE_EBINDMISS 0x10000
#define SCE_ECALLMISS 0x10001
#define SCE_EVERSIONMISS 0x10004

int VILauncher::LoadIrx(const char *name, int size, const char *arguments)
{
    char path[256];
    sprintf(path, "cdrom0:\\MODULES\\%s;1", name);
    int result = sceSifLoadModule(path, size, arguments);
    if (result < 0) {
        printf("Can't load module \"%s\"\n", path);
        switch (-result) {
        case SCE_EBINDMISS:
            printf("SCE_EBINDMISS\n");
            break;
        case SCE_EVERSIONMISS:
            printf("SCE_EVERSIONMISS\n");
            break;
        case SCE_ECALLMISS:
            printf("SCE_ECALLMISS\n");
            break;
        default:
            printf("ERR CODE : %d\n", result);
            break;
        }
        return -1;
    }
    return result;
}

int VILauncher::LoadIrx2(const char *name, int size, const char *arguments)
{
    char path[256];
    sprintf(path, "cdrom0:\\MODULES2\\%s;1", name);
    int result = sceSifLoadModule(path, size, arguments);
    if (result < 0) {
        printf("Can't load module \"%s\"\n", path);
        switch (-result) {
        case SCE_EBINDMISS:
            printf("SCE_EBINDMISS\n");
            break;
        case SCE_EVERSIONMISS:
            printf("SCE_EVERSIONMISS\n");
            break;
        case SCE_ECALLMISS:
            printf("SCE_ECALLMISS\n");
            break;
        default:
            printf("ERR CODE : %d\n", result);
            break;
        }
        return -1;
    }
    return result;
}

int LoadIrxRetry(const char *name, int size, const char *arguments, int retries)
{
    char path[256];
    VIString::snprintf(path, sizeof(path), "cdrom0:\\MODULES\\%s;1", name);
    printf("%s\n", path);
    int left = retries;
    int result;
    while ((result = sceSifLoadModule(path, size, arguments)) < 0 && left > 0) {
        printf("sceSifLoadModule: cannot load '%s'\n", path);
        left--;
    }
    return result < -1 ? -1 : result;
}

int LoadIrx2Retry(const char *name, int size, const char *arguments, int retries)
{
    char path[256];
    VIString::snprintf(path, sizeof(path), "cdrom0:\\MODULES2\\%s;1", name);
    printf("%s\n", path);
    int left = retries;
    int result;
    while ((result = sceSifLoadModule(path, size, arguments)) < 0 && left > 0) {
        printf("sceSifLoadModule: cannot load '%s'\n", path);
        left--;
    }
    return result < -1 ? -1 : result;
}
