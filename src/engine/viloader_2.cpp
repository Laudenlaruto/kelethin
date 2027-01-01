// srs/VILoader.
#include "viloader.h"

void VILoader::SetProgressCallback(void (*callback)(void *), void *data)
{
    parser.SetProgressCallback(callback, data);
    progress = callback;
    progressData = data;
}
