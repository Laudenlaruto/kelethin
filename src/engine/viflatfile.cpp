// Small accessors of srs/VIFlatFile.
#include "viflatfile.h"

char *VIFlatFile::GetFileData()
{
    return data;
}

int VIFlatFile::GetFileLength()
{
    return size;
}

VIFlatFileType VIFlatFile::GetFileType()
{
    return type;
}

char *VIFlatFile::GetFileName()
{
    return name;
}
