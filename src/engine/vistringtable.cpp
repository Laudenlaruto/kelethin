#include "vistringtable.h"

VIStringTable::~VIStringTable()
{
    Unload();
}

VIStringTable::VIStringTable()
{
    rows = 0;
    columns = 0;
    text = 0;
    index = 0;
}

void VIStringTable::Unload()
{
    if (text)
        delete[] (char *)text;
    if (index)
        delete[] (char *)index;
    rows = 0;
    columns = 0;
    text = 0;
    index = 0;
}
