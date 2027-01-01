// Small members of srs/VILoader.
#include "viloader.h"

int VILoader::AllComplete()
{
    return current == waiting.End();
}

int VILoader::IsResourceAvailable(int a0, unsigned int a1)
{
    unsigned long r0;
    unsigned int r1;
    return Find(a0, a1, r0, r1) != 0;
}

int VILoader::Load(int a0, unsigned int a1, unsigned long a2, unsigned int a3)
{
    return Load(a0, a1, a2, a3, -1);
}

int VILoader::Load(int a0, unsigned long a1, unsigned int a2, int a3)
{
    return Load(a0, 0, a1, a2, a3);
}

int VILoader::IsComplete(int a0)
{
    return waiting[a0].state == 3;
}

int VILoader::Open(int a0, const char *a1)
{
    return archives[a0].file.Open(a1, 0x61) < 0 ? -1 : 0;
}

int VILoader::Close(int a0)
{
    return archives[a0].file.Close() < 0 ? -1 : 0;
}
