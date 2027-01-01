// VIWndMcErr: memory card session id.
extern const char D_011D3660[];     // "VIGetMcSessionId()\n"
extern "C" void scePrintf(const char *fmt, ...);
extern unsigned long sSessionId;

unsigned long VIGetMcSessionId()
{
    scePrintf(D_011D3660);
    return sSessionId;
}
