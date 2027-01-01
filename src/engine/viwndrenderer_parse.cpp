// VIWndGenericRenderer: files from the server.
#include "viwndgenericrenderer.h"

void VIWndGenericRenderer::ParseHostsFile(VIFlatFile *file)
{
    if (file) {
        const char *text = file->GetFileData();
        int size = file->GetFileLength();
        if (text && size > 0)
            ParseHostsBuffer(text);
    }
}

void VIWndGenericRenderer::ParseConfigFile(VIFlatFile *file)
{
    if (file) {
        const char *text = file->GetFileData();
        int size = file->GetFileLength();
        if (text && size > 0)
            ParseConfigBuffer(text);
    }
}
