// Small accessors of srs/VIXMLCallbackData.
#include "vixmlhandler.h"

VIXMLHandler *VIXMLCallbackData::GetXMLHandler()
{
    return handler;
}

void VIXMLCallbackData::SetCallbackType(VIXMLCallbackType a0)
{
    type = a0;
}

void *VIXMLCallbackData::GetClientData()
{
    return context;
}

void VIXMLCallbackData::SetValue(char const * a0)
{
    text = a0;
}

void VIXMLHandler::SetClientData(void * a0)
{
    context = a0;
}

VIXMLCallbackType VIXMLCallbackData::GetCallbackType()
{
    return type;
}

char const *VIXMLCallbackData::GetValue()
{
    return text;
}

void *VIXMLHandler::GetClientData()
{
    return context;
}

const char *VIXMLCallbackData::GetTagName()
{
    return node ? node->name : 0;
}
