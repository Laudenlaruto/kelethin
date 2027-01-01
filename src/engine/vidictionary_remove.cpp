// VIDictionary::Remove.
#include "vidictionary.h"

int VIDictionary::Remove(VIResource &resource)
{
    int it = map.Find(resource.id);

    if (it == map.End()) {
        return -1;
    }
    return map.Erase(it) < 0 ? -1 : 0;
}
