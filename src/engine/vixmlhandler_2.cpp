// srs/VIXMLHandler.

#include "vixmlhandler.h"

void VIXMLHandler::PushXMLCallbackFunction(VIXMLCallback callback)
{
    if (callback) {
        callbacks.Insert(callback, callbacks.Begin());
        current = callback;
    }
}
