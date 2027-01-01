// srs/VIXMLHandler.
#include "vixmlhandler.h"

extern "C" char *xmlGetProp(_xmlNode *node, const char *name);

char *VIXMLCallbackData::GetAttribute(const char *name)
{
    if (!node || !name)
        return 0;
    return xmlGetProp(node, name);
}
