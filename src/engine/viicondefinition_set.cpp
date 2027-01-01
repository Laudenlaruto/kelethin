// VIIconDefinition: the picture of a file on the memory card.
#include "viicondefinition.h"

extern "C" char *strcpy(char *to, const char *from);

void VIIconDefinition::SetIcon(void *data, int size)
{
    iconData = data;
    iconSize = size;
    strcpy(icon, "static.ico");
    strcpy(copyIcon, "static.ico");
    strcpy(deleteIcon, "static.ico");
}
