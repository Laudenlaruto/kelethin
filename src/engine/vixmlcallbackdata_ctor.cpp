// VIXMLCallbackData: what the parser hands to a handler.
#include "vixmlhandler.h"

class VIXMLHandler;
struct _xmlNode;

VIXMLCallbackData::VIXMLCallbackData(VIXMLHandler *newHandler, VIXMLCallbackType newType, void *newData, _xmlNode *newNode, char *newText)
{
    handler = newHandler;
    SetCallbackType(newType);
    context = newData;
    node = newNode;
    text = newText;
}
