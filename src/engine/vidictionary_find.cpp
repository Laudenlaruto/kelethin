// VIDictionary: Add and Find.
#include "vimap.h"
#include "vidictionary.h"

int VIDictionary::Add(VIResource &resource, unsigned int id, VIResourceType type, int index)
{
    VIDictEntry entry;
    resource.id = id;
    entry.index = index;
    entry.type = type;
    return map.Insert(id, entry) < 0 ? -1 : 0;
}

int VIDictionary::Find(unsigned int id, VIResourceType &type, int &index)
{
    int i = map.Find(id);
    if (i == map.End())
        return 0;
    VIDictEntry &entry = map.nodes[i].value;
    type = entry.type;
    index = entry.index;
    return 1;
}

int VIDictionary::FindTyped(unsigned int id, VIResourceType type, int &index)
{
    int i = map.Find(id);
    VIDictEntry *entry;
    if (i == map.End() || type != (entry = &map.nodes[i].value)->type)
        return 0;
    index = entry->index;
    return 1;
}
