// srs/VIXMLHandler: walks through a document and names its elements to the callback.
#include "vixmlhandler.h"

extern "C" {
int strcmp(const char *a, const char *b);
_xmlDoc *xmlParseMemory(const char *text, int size);
_xmlNode *xmlDocGetRootElement(_xmlDoc *document);
void xmlFreeDoc(_xmlDoc *document);
}

// Expanded in this file.
inline VIXMLCallbackData::VIXMLCallbackData(VIXMLHandler *newHandler, VIXMLCallbackType newType, void *newContext, _xmlNode *newNode, char *newText)
{
    handler = newHandler;
    SetCallbackType(newType);
    context = newContext;
    node = newNode;
    text = newText;
}

inline void VIXMLCallbackData::SetCallbackType(VIXMLCallbackType newType)
{
    type = newType;
}

inline void VIXMLCallbackData::SetValue(const char *value)
{
    text = value;
}

void VIXMLHandler::ParseChild(_xmlNode *node)
{
    if (current) {
        _xmlNode *child = node->children;
        VIXMLCallbackData data(this, XML_BEGIN, context, node, 0);
        current(data);
        while (child) {
            if (child->name) {
                if (strcmp(child->name, "text") != 0)
                    ParseChild(child);
                else
                    data.SetValue(child->content);
            }
            child = child->next;
        }
        data.SetCallbackType(XML_END);
        current(data);
    }
}

int VIXMLHandler::Parse(const char *text, int size)
{
    _xmlDoc *document = xmlParseMemory(text, size);
    if (document) {
        _xmlNode *root = xmlDocGetRootElement(document);
        if (root)
            ParseChild(root);
        xmlFreeDoc(document);
        return 0;
    }
    return 1;
}
