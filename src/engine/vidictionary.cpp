// srs/VIDictionary.
#include "vidictionary.h"

VIDictionary::VIDictionary()
{
}

int VIDictionary::Init(int size)
{
    return map.Init(size) < 0 ? -1 : 0;
}

int VIDictionary::Clear()
{
    return map.Clear();
}

int VIDictionary::Size()
{
    return map.Size();
}
