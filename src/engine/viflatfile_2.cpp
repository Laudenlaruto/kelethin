// srs/VIFlatFileStructure.

#include "viflatfile.h"

VIFlatFile *VIFlatFileStructure::FindFile(const char *path)
{
    if (!path)
        return 0;
    if (path[0] == '/')
        path++;
    return root.FindFile(path);
}
