// Small functions of the system layer.
#define VIKEYBOARD_READ
#include "vitimer.h"
#include "vipad.h"
#include "../main/keyboard.h"
#include "vinetworkstatus.h"

extern "C" int printf(const char *format, ...);

extern int sFeatureFlags;

int VIGetFeatureFlags()
{
    return sFeatureFlags;
}

extern const char UTF8_charSizeArray[16];

// How many bytes the character has that starts here.
int UTF8_charSize(const char *text)
{
    unsigned char c = *text;
    if (!(c & 0x80))
        return 1;
    return UTF8_charSizeArray[(c & 0x3C) >> 2];
}

extern "C" long time(long *result)
{
    long now = (int)((long)VITimer::GetTime() / 1000);
    if (result)
        *result = now;
    return now;
}

bool CheckNetwork()
{
    printf("a\n");
    VINetworkStatus status;
    printf("c\n");
    status.Initialize();
    printf("b\n");
    if (status.CheckNetwork())
        return true;
    return false;
}

extern VIKeyboard *sKeyboard;
extern VIPad *sPad;

// Whether the player wants the film to stop.
int MovieStopCallback()
{
    VIConsolePad pad;
    VIConsoleKey key;
    if (sKeyboard->Read(key) == 1 && key.key == 27)
        return 1;
    // By the library's bits these two are the start and the cross button; the names in vipad.h are mixed up.
    if (sPad->Read(pad) && (pad.r1 != 0.0f || pad.left != 0.0f))
        return 1;
    return 0;
}

struct sceDNAS2InitData {
    int type;                   // 0x00
    const char *pass_phrase;    // 0x04
    int pass_phrase_size;       // 0x08
    const void *auth_data;      // 0x0C
    int auth_data_size;         // 0x10
};

extern "C" {
void *memset(void *p, int c, __SIZE_TYPE__ size);
int sceDNAS2InitNoHDD(sceDNAS2InitData *data, int priority, int a, int b, int c);
}
extern const char pass_phrase[];
extern const char auth_dat[];

int VIDnasInit()
{
    sceDNAS2InitData data;
    memset(&data, 0, sizeof(data));
    data.type = 1;
    data.auth_data = auth_dat;
    data.auth_data_size = 0x10000;
    data.pass_phrase = pass_phrase;
    data.pass_phrase_size = 8;
    int result = sceDNAS2InitNoHDD(&data, 48, 0, 0, 0);
    printf("rval=%d\n", result);
    return result;
}
