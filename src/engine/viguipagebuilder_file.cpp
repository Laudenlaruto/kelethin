// VIGUIPageBuilder: BuildPageFromFile.
#include "viguipagebuilder.h"
#include "vifile.h"

extern "C" {
void *malloc(__SIZE_TYPE__ size);
void free(void *p);
void *memset(void *p, int c, __SIZE_TYPE__ size);
}

VIGUIPage *VIGUIPageBuilder::BuildPageFromFile(const char *name)
{
    VIFile file;
    if (!name)
        return 0;
    if (file.Open(name, 33) != 0)
        return 0;
    file.Seek(0, VIFile::SEEK_FROM_END);
    int size = file.Tell();
    if (size <= 0)
        return 0;
    char *buffer = (char *)malloc(size + 1);
    memset(buffer, 0, size + 1);
    file.Seek(0, VIFile::SEEK_BEGIN);
    file.Read(buffer, size);
    file.Close();
    VIGUIPage *page = BuildPageFromBuffer(buffer, size);
    free(buffer);
    if (!page)
        return 0;
    page->SetName(name);
    return page;
}
