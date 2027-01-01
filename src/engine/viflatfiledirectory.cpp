// Small members of srs/VIFlatFileDirectory.

#include "viflatfile.h"

void VIFlatFileDirectory::AddFile(VIFlatFile *a0)
{
    if (a0)
        files.Add(a0);
}
