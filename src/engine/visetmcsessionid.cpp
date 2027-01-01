// Memory card session id.

extern "C" void scePrintf(const char *fmt, ...);

extern unsigned long sSessionId;

void VISetMcSessionId(unsigned long id)
{
    scePrintf("VISetMcSessionId()\n");
    sSessionId = id;
}
