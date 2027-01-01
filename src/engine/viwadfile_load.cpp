// srs/VIWadFile: reading one named entry into a buffer.
#include "vifile.h"
#include "viwadfile.h"

int VIWadFile::Load(const char *name, void *buffer, int size)
{
    VIWadEntry *e = LookupEntry(name);
    if (!e)
        return -1;
    if (size < e->size)
        return 0;
    if (file.Seek(e->offset + 0x100, VIFile::SEEK_BEGIN) < 0 || file.Read(buffer, e->size) < 0)
        return -1;
    return e->size;
}
