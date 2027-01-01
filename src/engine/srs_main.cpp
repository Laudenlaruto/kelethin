// srs_main: the online part of the game, started from the title.
#include "vitimer.h"
#include "vilauncher.h"
#include "vinetworkstatus.h"
#include "vilanguage.h"

extern "C" {
int printf(const char *format, ...);
int sprintf(char *to, const char *format, ...);
void *memset(void *to, int value, __SIZE_TYPE__ size);
char *strcpy(char *to, const char *from);
void exit(int code) __attribute__((noreturn));
void sceGsResetPath(void);
int sceDmaReset(int mode);
void sceSifInitRpc(unsigned int mode);
int sceSifInitIopHeap(void);
void LoadExecPS2(const char *name, int count, char **arguments);
int ezNetCtlDownInterface(int interface);
int exitEzNetCnf();
int exitEzNetCtl();
}

void VIMemCardSetProductId(const char *id);
void VIMemCardSetProductTitle(const char *title);
void VIDisplayLoadingScreen(bool next);
void ClearVRAM(unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha);

enum { MODE_SERVER = 1, MODE_CLIENT = 2 };

extern int g_mode;
extern int g_myIndex;
extern char g_ips[4][24];
extern int g_ports[4];
extern char g_localClientIps[4][24];
extern int g_localClientPorts[4];
extern int g_numClients;
extern char g_localIp[24];
extern char *s_argv[2];
extern char s_buf[];

// PC64: a register of the PS2's DMA
#define D_PCR ((volatile unsigned int *)0x1000E020)

// as the function of that name, which retail expands here
static inline int HasNetwork()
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

int srs_main(const char *host, int *mode, int *count, char **ips, int *ports, int *index, char **localIps, int *localPorts,
             bool unused, const char *a, const char *b, int port)
{
    static int first = 1;
    VILauncher launcher;

    printf("1\n");
    printf("2\n");
    bool network = HasNetwork();
    printf("3\n");
    if (*mode == MODE_SERVER)
        printf("Server mode\n");
    else if (*mode == MODE_CLIENT)
        printf("Client mode\n");
    else
        printf("Unknown mode\n");
    memset(g_ips, 0, sizeof(g_ips));
    memset(g_ports, 0, sizeof(g_ports));
    memset(g_localIp, 0, sizeof(g_localIp));
    memset(g_localClientIps, 0, sizeof(g_localClientIps));
    memset(g_localClientPorts, 0, sizeof(g_localClientPorts));
    sceGsResetPath();
    if (first) {
        sceDmaReset(1);
        *D_PCR |= 2;
        sceSifInitRpc(0);
        sceSifInitIopHeap();
    }
    first = 0;
    if (launcher.Init(network) < 0) {
        printf("launcher init() failed!\n");
        exit(-1);
    }
    VILanguage::SetDefault(VILANGUAGE_ENGLISH);
    VIMemCardSetProductId("BASLUS-20565EQONLINE");
    VIMemCardSetProductTitle("EverQuest Online\nAdventures");
    VIDisplayLoadingScreen(true);
    VITimer::Init();
    int choice;
    if (network)
        choice = launcher.Setup();
    else
        choice = 0;
    ClearVRAM(0, 0, 0, 0);
    switch (choice) {
    case 2:
        s_argv[0] = "language";
        s_argv[1] = s_buf;
        sprintf(s_buf, "%d", VILanguage::GetDefault());
        launcher.Free();
        LoadExecPS2("cdrom0:\\NTGUI2.ELF;1", 2, s_argv);
        break;
    case 4:
    case 5:
        launcher.Free();
        VITimer::Close();
        ezNetCtlDownInterface(0);
        exitEzNetCnf();
        exitEzNetCtl();
        return 0;
    case -1:
    case 0:
    case 1:
    case 3:
        break;
    }
    int result = launcher.Station(*mode, host, a, b, port) == 1 ? 0 : 100;
    printf("Whoop de doo!\n");
    exitEzNetCnf();
    exitEzNetCtl();
    *mode = g_mode;
    *count = g_numClients;
    for (int i = 0; i < *count; i++) {
        strcpy(ips[i], g_ips[i]);
        ports[i] = g_ports[i];
        strcpy(localIps[i], g_localClientIps[i]);
        localPorts[i] = g_localClientPorts[i];
    }
    *index = g_myIndex;
    ClearVRAM(0, 0, 0, 0);
    VITimer::Close();
    return result;
}
