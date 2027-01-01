// Small members of srs/VIWadFile.
#include "vifile.h"
#include "viwadfile.h"

int VIWadFile::GetSize(const char *a0)
{
    VIWadEntry *e = LookupEntry(a0);
    if (e)
        return e->size;
    return -1;
}

void VIWadFile::Free()
{
    file.Close();
    if (entries)
        delete[] (char *)entries;
    entries = 0;
}

int VIWadFile::Init(const char *a0)
{
    if (file.Open(a0, 0x21) < 0)
        return -1;
    return SharedInit();
}

int VIWadFile::Init(void *a0, int a1)
{
    if (file.Open(a0, a1, 0x21, a1) < 0)
        return -1;
    return SharedInit();
}
