// srs/VIXMLHandler: the callback stack.
#include "vixmlhandler.h"

void VIXMLHandler::PopXMLCallbackFunction()
{
    if (callbacks.Size()) {
        ptrint it = callbacks.Erase(callbacks.Begin());
        if (it == callbacks.End())
            current = 0;
        else
            current = ((VIList<VIXMLCallback>::Node *)it)->item;
    }
}
