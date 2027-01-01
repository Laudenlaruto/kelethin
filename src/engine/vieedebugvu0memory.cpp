// srs/VIEEDebugVU0Memory.

extern "C" int sceSifStopModule(int id, int argSize, const char *args, int *result);
extern "C" int sceSifUnloadModule(int id);

void VIEEDebugVU0Memory(int start, int end)
{
    while (start <= end)
        start++;
}

void VIEEDebugVU1Memory(int start, int end)
{
    while (start <= end)
        start++;
}

void VIEEUnloadIrx(int id)
{
    int result;
    sceSifStopModule(id, 0, 0, &result);
    sceSifUnloadModule(id);
}
