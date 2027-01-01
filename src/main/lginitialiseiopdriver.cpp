// InitialiseIopDriver (unit main/setup_kbd_device), on its own: the IOP buffer and client structs are typed here only.
struct IopClient {
    char pad0[0x28];
    int sema;                   // 0x28
    char pad2C[0x14];
    unsigned short f40;
    unsigned short pad42;
    unsigned short f44;
};

struct IopBuf {
    char pad[0x2C0];
    unsigned short a;
    unsigned short b;
    union {
        short c;
        signed char cb[2];
    } c;
    union {
        short d;
        unsigned char db[2];
    } d;
    int e;
};

extern IopClient GLibData;
extern IopBuf LocalData;
extern char kdm_rpccall_end[];

extern "C" int printf(const char *, ...);
extern "C" int WaitSema(int);
extern "C" int sceSifCallRpc(void *, int, int, void *, int, void *, int, void *, void *);

extern "C" void InitialiseIopDriver(void) { LocalData.a = GLibData.f40;
    LocalData.b = GLibData.f44;
    LocalData.c.c = 0x106;
    LocalData.d.d = 0;
    LocalData.e = 0;
    if (sceSifCallRpc(&GLibData, 3, 1, &LocalData.a, 0x10, &LocalData.a, 0x10, kdm_rpccall_end, &LocalData.a) >= 0)
        WaitSema(GLibData.sema);
    if (LocalData.e != 0)
        while (1)
            ;
    printf("driver version = %d.%02d\n", LocalData.c.cb[1], LocalData.d.db[0]);
    if (LocalData.c.c != LocalData.d.d)
        while (1)
            ;
}
