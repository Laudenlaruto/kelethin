// VIGUIPageBuilder::BuildPageFromBuffer.
#include "vixmlhandler.h"
#include "viguipagebuilder.h"

typedef void (*VIXMLCallback)(VIXMLCallbackData);

void TopLevelXMLHandler(VIXMLCallbackData data);

VIGUIPage *VIGUIPageBuilder::BuildPageFromBuffer(const char *buffer, int length)
{
    if (!buffer || length <= 0) {
        return 0;
    }
    VIXMLHandler handler;
    handler.SetClientData(this);
    handler.PushXMLCallbackFunction(TopLevelXMLHandler);
    handler.Parse(buffer, length);
    return page;
}
