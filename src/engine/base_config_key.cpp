// Base::CConfig: finding a section.
#include "baseconfig.h"

extern "C" {
char *strcpy(char *to, const char *from);
char *strcat(char *to, const char *from);
char *strstr(const char *s, const char *wanted);
char *strchr(const char *s, int c);
}

namespace Base {

int CConfig::FindKey(char *key)
{
    if (!text)
        return 0;
    if (!key)
        return 1;
    strcpy(value, "[");
    strcat(value, key);
    strcat(value, "]");
    strupr(value);
    position = strstr(text, value);
    if (!position)
        return 0;
    position = strchr(position, ']');
    if (!position)
        return 0;
    position++;
    return 1;
}

}
