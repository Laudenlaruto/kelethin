// VIGUIText and what it is made of: the constructors, and the text itself.
#include "viguitext.h"

#ifndef FAYDARK_PC
void *operator new(__SIZE_TYPE__ size) throw();
#endif

extern "C" {
void *malloc(__SIZE_TYPE__ size);
void free(void *p);
void *memset(void *p, int c, __SIZE_TYPE__ size);
__SIZE_TYPE__ strlen(const char *s);
char *strncpy(char *to, const char *from, __SIZE_TYPE__ size);
}

class VIWndGenericRenderer;
class VIGUIDataStore;

void VIGUIStringDataModel::SetString(const char *newText)
{
    if (newText) {
        int size = strlen(newText);
        if (limit != -1)
            size = limit < size ? limit : size;
        if (text) {
            free(text);
            text = 0;
        }
        text = (char *)malloc(size + 1);
        memset(text, 0, size + 1);
        if (text)
            strncpy(text, newText, size);
    }
}

VIGUIText::VIGUIText(const char *name, VIWndGenericRenderer *renderer, VIGUIDataStore *store) : VIGUIObject(name, GUITYPE_TEXT, renderer, store)
{
    model = new VIGUIStringDataModel;
    SetTextColor(VIColor32F(0.0f, 0.0f, 0.0f, 1.0f));
    SetRollColor(VIColor32F(0.0f, 0.0f, 200.0f, 1.0f));
    maxChars = -1;
    shadow = 1;
    alignment = 0;
    wrap = 0;
    password = 0;
    ellipses = 0;
    ellipsesTime = 0;
}

VIGUIText::VIGUIText(const char *name, GUIType type, VIWndGenericRenderer *renderer, VIGUIDataStore *store) : VIGUIObject(name, type, renderer, store)
{
    model = new VIGUIStringDataModel;
    SetTextColor(VIColor32F(0.0f, 0.0f, 0.0f, 1.0f));
    SetRollColor(VIColor32F(0.0f, 0.0f, 200.0f, 1.0f));
    maxChars = -1;
    shadow = 1;
    alignment = 0;
    wrap = 0;
    password = 0;
    ellipses = 0;
    ellipsesTime = 0;
}
