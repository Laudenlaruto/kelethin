// VIFlatFileDirectory::Initialize.
#include "viflatfile.h"

extern "C" {
void free(void *ptr);
char *__wrap_strdup(const char *str);
}

void VIFlatFileDirectory::Initialize(VIFlatFileDirectory *newParent, const char *newName)
{
    if (newName) {
        parent = newParent;
        if (name) {
            free(name);
        }
        name = __wrap_strdup(newName);
    }
}
