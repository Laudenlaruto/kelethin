// VIFlatFile constructor.
#include "viflatfile.h"
VIFlatFile::VIFlatFile(VIFlatFileType t)
{
    type = t;
    size = -1;
    data = 0;
    name = 0;
}
