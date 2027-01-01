// VILauncher: brings the console up for the online part, and starts it (srs/VILauncher).
#ifndef VILAUNCHER_H
#define VILAUNCHER_H

class VILauncher {
public:
    VILauncher();
    ~VILauncher();
    int Init(bool restart);
    void Free();
    int LoadIrx(const char *name, int size, const char *arguments);
    int LoadIrx2(const char *name, int size, const char *arguments);
    void PreparePowerOff();
    void UnpreparePowerOff();
    int Setup();
    int Station(int mode, const char *host, const char *a, const char *b, int port);
    void Client();
    int UnpackAndVerify(void *a0, int a1, void **a2, int *a3, int a4);

    int f0;                     // 0x000
    int f4;                     // 0x004
    char user[256];             // 0x008
    char password[256];         // 0x108
};

#endif
