// VIFlatFileStructure: the root directory, "/".
#include "viflatfile.h"

extern "C" {
void free(void *p);
char *__wrap_strdup(const char *s);
}

// Expanded in this file.
inline VIFlatFileDirectory::VIFlatFileDirectory()
{
    parent = 0;
}

inline void VIFlatFileDirectory::Initialize(VIFlatFileDirectory *newParent, const char *newName)
{
    if (newName) {
        parent = newParent;
        if (name)
            free(name);
        name = __wrap_strdup(newName);
    }
}

VIFlatFileStructure::VIFlatFileStructure()
{
    root.Initialize(0, "/");
}
