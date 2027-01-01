// srs/VIXMLHandler: integer attributes.
#include "vixmlhandler.h"

extern "C" char *xmlGetProp(_xmlNode *node, const char *name);
extern "C" int atoi(const char *s);
extern "C" void free(void *p);

int VIXMLCallbackData::GetIntegerAttribute(const char *name, int value)
{
    char *s;
    if (!node || !name)
        s = 0;
    else
        s = xmlGetProp(node, name);
    if (s) {
        value = atoi(s);
        free(s);
    }
    return value;
}
