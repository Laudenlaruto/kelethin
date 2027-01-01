// VIUSocketRecvThread: release the message pool.
extern void *sMessagePool;
extern "C" void free(void *p);

void VIFreeUSocketExApi()
{
    free(sMessagePool);
}
