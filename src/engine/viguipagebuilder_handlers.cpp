// VIGUIPageBuilder: what the tags of a page's description make, one handler for every kind of object.
#include "viwnd.h"
#include "viguibutton.h"
#include "viguicombobox.h"
#include "viguitogglebutton.h"
#include "viguipagebuilder.h"
#include "vixmlhandler.h"

// The library's operator for everything that has an operator==.
template <class T> inline bool operator!=(const T &a, const T &b)
{
    return !(a == b);
}

extern "C" {
int strcmp(const char *a, const char *b);
int strcasecmp(const char *a, const char *b);
int atoi(const char *text);
int printf(const char *format, ...);
int sprintf(char *to, const char *format, ...);
void free(void *p);
}

class VIUI;
class VIWndGenericRenderer;

// Retail expands these two here.
inline void VIGUIText::SetEllipses(bool on) { ellipses = on; }
inline void VIGUIText::SetPasswordMode(bool on) { password = on; }
class VIGUIPage;
class VIXMLHandler;

extern "C" int VIHashResourceID(const char *name);

class VIGUIDataStore;

extern char *VIGUIStateCodes[56];

char *FilterTokens(VIUI *ui, const char *text);
void ObjectXMLHandler(VIXMLCallbackData data);
void TextXMLHandler(VIXMLCallbackData data);
void PageXMLHandler(VIXMLCallbackData data);

int GetTextureID(const char *name)
{
    if (!name)
        return 0;
    int texture;
    if (strcmp(name, "DarkTile") == 0)
        texture = 91;
    else if (strcmp(name, "BlueTile") == 0)
        texture = 32;
    else if (strcasecmp(name, "GrayTile") == 0)
        texture = 51;
    else if (strcasecmp(name, "MetalTopTile") == 0)
        texture = 37;
    else if (strcasecmp(name, "TitleTile") == 0)
        texture = 34;
    else if (strcasecmp(name, "MetalLeftTile") == 0)
        texture = 42;
    else if (strcasecmp(name, "Scrollwork") == 0)
        texture = 4;
    else if (strcasecmp(name, "BluePointerR") == 0)
        texture = 89;
    else if (strcasecmp(name, "BluePointerL") == 0)
        texture = 88;
    else if (strcasecmp(name, "BluePointerU") == 0)
        texture = 90;
    else if (strcasecmp(name, "BluePointerD") == 0)
        texture = 87;
    else if (strcasecmp(name, "LoginBarTop") == 0)
        texture = 163;
    else if (strcasecmp(name, "LoginBarVert") == 0)
        texture = 161;
    else if (strcasecmp(name, "LoginBarBott") == 0)
        texture = 162;
    else if (strcasecmp(name, "LoginBarTop") == 0)
        texture = 163;
    else if (strcasecmp(name, "TopBlueGem") == 0)
        texture = 145;
    else if (strcasecmp(name, "TopRedGem") == 0)
        texture = 144;
    else if (strcasecmp(name, "BottomBlueGem") == 0)
        texture = 147;
    else if (strcasecmp(name, "BottomRedGem") == 0)
        texture = 146;
    else if (strcasecmp(name, "LoginParchScroll") == 0)
        texture = 143;
    else if (strcasecmp(name, "LoginPlaqueLeft") == 0)
        texture = 148;
    else if (strcasecmp(name, "LoginPlaqueTile") == 0)
        texture = 167;
    else if (strcasecmp(name, "ParchIndentCap") == 0)
        texture = 141;
    else if (strcasecmp(name, "ParchIndentTile") == 0)
        texture = 150;
    else if (strcasecmp(name, "DarkTile") == 0)
        texture = 91;
    else if (strcasecmp(name, "TargetCap") == 0)
        texture = 25;
    else if (strcasecmp(name, "TargetTile") == 0)
        texture = 26;
    else if (strcasecmp(name, "StationX") == 0)
        texture = 173;
    else if (strcasecmp(name, "StationSqr") == 0)
        texture = 174;
    else if (strcasecmp(name, "StationTri") == 0)
        texture = 175;
    else if (strcasecmp(name, "StationCir") == 0)
        texture = 176;
    else if (strcasecmp(name, "TextCapL") == 0)
        texture = 177;
    else if (strcasecmp(name, "TextCapR") == 0)
        texture = 178;
    else if (strcasecmp(name, "TextTile") == 0)
        texture = 179;
    else if (strcasecmp(name, "CBox") == 0)
        texture = 180;
    else if (strcasecmp(name, "CBoxCheck") == 0)
        texture = 181;
    else if (strcasecmp(name, "ButtonCapL") == 0)
        texture = 182;
    else if (strcasecmp(name, "ButtonCapR") == 0)
        texture = 183;
    else if (strcasecmp(name, "ButtonTile") == 0)
        texture = 184;
    else {
        printf("!!Warning: using numeric text id %s\n", name);
        texture = atoi(name);
    }
    return texture;
}

void ObjectXMLHandler(VIXMLCallbackData data)
{
    VIGUIPageBuilder *builder = (VIGUIPageBuilder *)data.GetClientData();
    if (!builder)
        return;
    VIXMLHandler *handler = data.GetXMLHandler();
    if (!handler)
        return;
    const char *tag = data.GetTagName();
    if (!tag)
        return;
    VIGUIObject *object = builder->GetCurrentGUIObject();
    if (!object)
        return;
    if (data.GetCallbackType() == XML_BEGIN) {
        if (strcasecmp(tag, "Position") == 0) {
            int x = data.GetIntegerAttribute("x", 0);
            int y = data.GetIntegerAttribute("y", 0);
            object->SetPosition(x, y);
        } else if (strcasecmp(tag, "SelectorPos") == 0) {
            int x = data.GetIntegerAttribute("x", -1);
            int y = data.GetIntegerAttribute("y", -1);
            VIGUIPage *page = builder->GetCurrentGUIPage();
            if (page) {
                page->SetSelectorX(x);
                page->SetSelectorY(y);
            }
        } else if (strcasecmp(tag, "SelectEffect") == 0) {
            char *type = data.GetAttribute("type");
            if (type) {
                if (strcasecmp(type, "scrollleft") == 0)
                    object->SetSelectEffect(SELECTEFFECT_SCROLLLEFT);
                else if (strcasecmp(type, "fadealpha") == 0)
                    object->SetSelectEffect(SELECTEFFECT_FADEALPHA);
                free(type);
            }
            object->SetSelectedX(data.GetIntegerAttribute("xtarget", 0));
            object->SetSelectedAlpha(data.GetIntegerAttribute("alphatarget", 255) / 255.0f);
        } else if (strcasecmp(tag, "ButtonPos") == 0) {
            int x = data.GetIntegerAttribute("x", 0);
            int y = data.GetIntegerAttribute("y", 0);
            object->SetButtonPosition(x, y);
        } else if (strcasecmp(tag, "ImageOffset") == 0) {
            int x = data.GetIntegerAttribute("x", 0);
            int y = data.GetIntegerAttribute("y", 0);
            object->SetImageOffset(x, y);
        } else if (strcasecmp(tag, "BGColor") == 0) {
            float r = data.GetIntegerAttribute("r", 0) / 255.0f;
            float g = data.GetIntegerAttribute("g", 0) / 255.0f;
            float b = data.GetIntegerAttribute("b", 0) / 255.0f;
            float a = data.GetIntegerAttribute("a", 0) / 255.0f;
            object->SetBGColor(VIColor32F(r, g, b, a));
        } else if (strcasecmp(tag, "Image") == 0) {
            char *name = data.GetAttribute("imageName");
            char *type = data.GetAttribute("imageType");
            char *tile = data.GetAttribute("tile");
            char *cap = data.GetAttribute("capTexture");
            object->SetAlpha(data.GetIntegerAttribute("alpha", 255) / 255.0f);
            if (name) {
                object->SetTextureID(VIHashResourceID(name));
                free(name);
            } else if (type) {
                object->SetTexture((VIUITexId)GetTextureID(type));
                free(type);
            }
            if (tile) {
                if (strcasecmp(tile, "horiz") == 0)
                    object->SetTileType(TILETYPE_HORIZ);
                else if (strcasecmp(tile, "vert") == 0)
                    object->SetTileType(TILETYPE_VERT);
                else if (strcasecmp(tile, "both") == 0)
                    object->SetTileType(TILETYPE_BOTH);
                free(tile);
            }
            if (cap) {
                object->SetCapTexture((VIUITexId)GetTextureID(cap));
                free(cap);
            }
        } else if (strcasecmp(tag, "Size") == 0) {
            int width = data.GetIntegerAttribute("width", -1);
            int height = data.GetIntegerAttribute("height", -1);
            if (width != -1 && height != -1)
                object->SetSize(width, height);
        } else if (strcasecmp(tag, "Tileset") == 0) {
            char *type = data.GetAttribute("type");
            if (type) {
                if (strcasecmp(type, "Parchment") == 0)
                    object->SetTileSet(TILESET_PARCHMENT);
                free(type);
            }
        } else if (strcasecmp(tag, "Depth") == 0) {
            object->SetDepthLevel(data.GetIntegerAttribute("index", 0));
        }
    } else if (data.GetCallbackType() == XML_END) {
        if (strcasecmp(tag, "Object") == 0) {
            handler->PopXMLCallbackFunction();
            VIGUIPage *page = builder->GetCurrentGUIPage();
            if (page)
                page->AddGUIObject(object);
        } else if (strcasecmp(tag, "Selector") == 0) {
            handler->PopXMLCallbackFunction();
            VIGUIPage *page = builder->GetCurrentGUIPage();
            if (page)
                page->SetSelector(object);
        }
    }
}

void TextXMLHandler(VIXMLCallbackData data)
{
    VIGUIPageBuilder *builder = (VIGUIPageBuilder *)data.GetClientData();
    if (!builder)
        return;
    builder->GetGenericRenderer();
    VIUI *ui = VIWnd::mUI;
    VIXMLHandler *handler = data.GetXMLHandler();
    if (!handler)
        return;
    const char *tag = data.GetTagName();
    if (!tag)
        return;
    VIGUIText *text = (VIGUIText *)builder->GetCurrentGUIObject();
    if (!text)
        return;
    GUIType type = text->GetGUIType();
    if (type != GUITYPE_TEXT && type != GUITYPE_BUTTON && type != GUITYPE_COMBOBOX)
        return;
    if (data.GetCallbackType() == XML_BEGIN) {
        if (strcasecmp(tag, "TextColor") == 0) {
            float r = data.GetIntegerAttribute("r", 0) / 255.0f;
            float g = data.GetIntegerAttribute("g", 0) / 255.0f;
            float b = data.GetIntegerAttribute("b", 0) / 255.0f;
            text->SetTextColor(VIColor32F(r, g, b, 1.0f));
            return;
        } else if (strcasecmp(tag, "RollColor") == 0) {
            float r = data.GetIntegerAttribute("r", 0) / 255.0f;
            float g = data.GetIntegerAttribute("g", 0) / 255.0f;
            float b = data.GetIntegerAttribute("b", 0) / 255.0f;
            text->SetRollColor(VIColor32F(r, g, b, 1.0f));
            return;
        } else if (strcasecmp(tag, "EditLabel") == 0) {
            char *title = data.GetAttribute("title");
            if (title) {
                text->SetEditLabel(FilterTokens(ui, title));
                free(title);
            }
        } else if (strcasecmp(tag, "MaxChars") == 0) {
            int size = data.GetIntegerAttribute("size", -1);
            if (size != -1)
                text->SetMaxChars(size);
        } else if (strcasecmp(tag, "Shadow") == 0) {
            char *active = data.GetAttribute("active");
            if (active) {
                if (strcasecmp(active, "false") == 0)
                    text->SetShadow(false);
                else
                    text->SetShadow(true);
                free(active);
            }
        } else if (strcasecmp(tag, "Wrap") == 0) {
            char *mode = data.GetAttribute("mode");
            if (mode) {
                if (strcasecmp(mode, "true") == 0)
                    text->SetWrapMode(true);
                else
                    text->SetWrapMode(false);
                free(mode);
            }
        } else if (strcasecmp(tag, "Password") == 0) {
            char *mode = data.GetAttribute("mode");
            if (mode) {
                if (strcasecmp(mode, "true") == 0)
                    text->SetPasswordMode(true);
                else
                    text->SetPasswordMode(false);
                free(mode);
            }
        }
    } else if (data.GetCallbackType() == XML_END) {
        if (strcasecmp(tag, "Text") == 0) {
            handler->PopXMLCallbackFunction();
            VIGUIPage *page = builder->GetCurrentGUIPage();
            if (!page)
                return;
            int x = text->GetButtonX();
            int y = text->GetButtonY();
            if (x == -1 || y == -1)
                page->AddGUIObject(text);
            else
                page->AddGUIObject(text, x, y);
        }
    }
    ObjectXMLHandler(data);
}

void ButtonXMLHandler(VIXMLCallbackData data)
{
    VIGUIPageBuilder *builder = (VIGUIPageBuilder *)data.GetClientData();
    if (!builder)
        return;
    VIXMLHandler *handler = data.GetXMLHandler();
    if (!handler)
        return;
    const char *tag = data.GetTagName();
    if (!tag)
        return;
    VIGUIObject *object = builder->GetCurrentGUIObject();
    if (!object)
        return;
    GUIType type = object->GetGUIType();
    if (type != GUITYPE_BUTTON)
        return;
    if (data.GetCallbackType() == XML_BEGIN) {
        TextXMLHandler(data);
    } else if (data.GetCallbackType() == XML_END) {
        if (strcasecmp(tag, "Button") == 0) {
            handler->PopXMLCallbackFunction();
            VIGUIPage *page = builder->GetCurrentGUIPage();
            if (page) {
                int x = object->GetButtonX();
                int y = object->GetButtonY();
                if (x == -1 || y == -1)
                    page->AddGUIObject(object);
                else
                    page->AddGUIObject(object, x, y);
            }
        }
    }
}

void ComboXMLHandler(VIXMLCallbackData data)
{
    VIGUIPageBuilder *builder = (VIGUIPageBuilder *)data.GetClientData();
    if (!builder)
        return;
    builder->GetGenericRenderer();
    VIUI *ui = VIWnd::mUI;
    VIXMLHandler *handler = data.GetXMLHandler();
    if (!handler)
        return;
    const char *tag = data.GetTagName();
    if (!tag)
        return;
    VIGUIComboBox *combo = (VIGUIComboBox *)builder->GetCurrentGUIObject();
    if (!combo)
        return;
    GUIType type = combo->GetGUIType();
    if (type != GUITYPE_COMBOBOX)
        return;
    if (data.GetCallbackType() == XML_BEGIN) {
        if (strcasecmp(tag, "Option") == 0) {
            char *name = data.GetAttribute("name");
            int low = data.GetIntegerAttribute("minRange", 0);
            int high = data.GetIntegerAttribute("maxRange", 0);
            char *range = data.GetAttribute("namedRange");
            if (name) {
                combo->AddOption(FilterTokens(ui, name));
                free(name);
            }
            if (high != low) {
                for (int i = low; i <= high; i++) {
                    char number[16];
                    sprintf(number, "%i", i);
                    combo->AddOption(number);
                }
            }
            if (range && strcasecmp(range, "states") == 0) {
                for (int i = 0; VIGUIStateCodes[i]; i++)
                    combo->AddOption(VIGUIStateCodes[i]);
            }
        } else if (strcasecmp(tag, "PopupSize") == 0) {
            int width = data.GetIntegerAttribute("width", -1);
            int height = data.GetIntegerAttribute("height", 75);
            combo->SetPopupSize(width, height);
        }
    } else if (data.GetCallbackType() == XML_END) {
        if (strcasecmp(tag, "ComboBox") == 0) {
            handler->PopXMLCallbackFunction();
            VIGUIPage *page = builder->GetCurrentGUIPage();
            if (page) {
                int x = combo->GetButtonX();
                int y = combo->GetButtonY();
                if (x != -1 && y != -1)
                    page->AddGUIObject(combo, x, y);
                else
                    page->AddGUIObject(combo);
            }
            return;
        }
    }
    TextXMLHandler(data);
}

void ToggleXMLHandler(VIXMLCallbackData data)
{
    VIGUIPageBuilder *builder = (VIGUIPageBuilder *)data.GetClientData();
    if (!builder)
        return;
    VIXMLHandler *handler = data.GetXMLHandler();
    if (!handler)
        return;
    const char *tag = data.GetTagName();
    if (!tag)
        return;
    VIGUIObject *object = builder->GetCurrentGUIObject();
    if (!object)
        return;
    GUIType type = object->GetGUIType();
    if (type != GUITYPE_TOGGLE)
        return;
    if (data.GetCallbackType() == XML_BEGIN) {
        if (strcasecmp(tag, "ToggleImage") == 0) {
            char *image = data.GetAttribute("imageType");
            if (image) {
                ((VIGUIToggleButton *)object)->SetToggleTexture((VIUITexId)GetTextureID(image));
                free(image);
            }
            return;
        }
    } else if (data.GetCallbackType() == XML_END) {
        if (strcasecmp(tag, "Toggle") == 0) {
            handler->PopXMLCallbackFunction();
            VIGUIPage *page = builder->GetCurrentGUIPage();
            if (!page)
                return;
            int x = object->GetButtonX();
            int y = object->GetButtonY();
            if (x == -1 || y == -1)
                page->AddGUIObject(object);
            else
                page->AddGUIObject(object, x, y);
        }
    }
    ObjectXMLHandler(data);
}

void PageXMLHandler(VIXMLCallbackData data)
{
    VIGUIPageBuilder *builder = (VIGUIPageBuilder *)data.GetClientData();
    if (!builder)
        return;
    builder->GetGenericRenderer();
    VIUI *ui = VIWnd::mUI;
    VIXMLHandler *handler = data.GetXMLHandler();
    if (!handler)
        return;
    const char *tag = data.GetTagName();
    if (!tag)
        return;
    if (data.GetCallbackType() == XML_BEGIN) {
        if (strcasecmp(tag, "Text") == 0) {
            char *name = data.GetAttribute("name");
            char *value = data.GetAttribute("val");
            char *alignment = data.GetAttribute("alignment");
            VIGUIText *text = new VIGUIText(name, builder->GetGenericRenderer(), (VIGUIDataStore *)handler);
            if (name)
                free(name);
            if (value) {
                text->GetStringDataModel()->SetString(FilterTokens(ui, value));
                free(value);
            }
            if (alignment) {
                if (strcasecmp(alignment, "center") == 0)
                    text->SetAlignment(ALIGNMENT_CENTER);
                free(alignment);
            }
            builder->SetCurrentGUIObject(text);
            handler->PushXMLCallbackFunction(TextXMLHandler);
        } else if (strcasecmp(tag, "Toggle") == 0) {
            char *name = data.GetAttribute("name");
            VIGUIToggleButton *toggle = new VIGUIToggleButton(name, builder->GetGenericRenderer(), (VIGUIDataStore *)handler);
            if (name)
                free(name);
            builder->SetCurrentGUIObject(toggle);
            handler->PushXMLCallbackFunction(ToggleXMLHandler);
        } else if (strcasecmp(tag, "ComboBox") == 0) {
            bool list = false;
            char *name = data.GetAttribute("name");
            char *value = data.GetAttribute("val");
            char *alignment = data.GetAttribute("alignment");
            char *action = data.GetAttribute("action");
            char *listMode = data.GetAttribute("listMode");
            if (listMode && strcmp(listMode, "true") == 0) {
                list = true;
                free(listMode);
            }
            VIGUIComboBox *combo = new VIGUIComboBox(name, builder->GetGenericRenderer(), (VIGUIDataStore *)handler, list);
            if (name)
                free(name);
            if (value) {
                combo->GetStringDataModel()->SetString(FilterTokens(ui, value));
                free(value);
            }
            if (alignment) {
                if (strcasecmp(alignment, "center") == 0)
                    combo->SetAlignment(ALIGNMENT_CENTER);
                free(alignment);
            }
            if (action) {
                combo->SetAction(action);
                free(action);
            }
            builder->SetCurrentGUIObject(combo);
            handler->PushXMLCallbackFunction(ComboXMLHandler);
        } else if (strcasecmp(tag, "Button") == 0) {
            char *name = data.GetAttribute("name");
            char *value = data.GetAttribute("val");
            char *nextPage = data.GetAttribute("nextPage");
            char *action = data.GetAttribute("action");
            char *alignment = data.GetAttribute("alignment");
            VIGUIButton *button = new VIGUIButton(name, builder->GetGenericRenderer(), (VIGUIDataStore *)handler);
            if (name)
                free(name);
            if (value) {
                button->GetStringDataModel()->SetString(FilterTokens(ui, value));
                free(value);
            }
            if (nextPage) {
                button->SetNextPage(nextPage);
                free(nextPage);
            }
            if (action) {
                button->SetAction(action);
                free(action);
            }
            if (alignment) {
                if (strcasecmp(alignment, "center") == 0)
                    button->SetAlignment(ALIGNMENT_CENTER);
                free(alignment);
            }
            builder->SetCurrentGUIObject(button);
            handler->PushXMLCallbackFunction(ButtonXMLHandler);
        } else if (strcasecmp(tag, "Object") == 0 || strcasecmp(tag, "Selector") == 0) {
            char *name = data.GetAttribute("name");
            VIGUIObject *object = new VIGUIObject(name, GUITYPE_EDIT, builder->GetGenericRenderer(), (VIGUIDataStore *)handler);
            if (name)
                free(name);
            builder->SetCurrentGUIObject(object);
            handler->PushXMLCallbackFunction(ObjectXMLHandler);
        }
    } else if (data.GetCallbackType() == XML_END) {
        if (strcasecmp(tag, "Text") == 0)
            handler->PopXMLCallbackFunction();
    }
}

void TopLevelXMLHandler(VIXMLCallbackData data)
{
    VIGUIPageBuilder *builder = (VIGUIPageBuilder *)data.GetClientData();
    if (builder) {
        VIXMLHandler *handler = data.GetXMLHandler();
        if (handler) {
            const char *tag = data.GetTagName();
            if (tag) {
                if (data.GetCallbackType() == XML_BEGIN) {
                    if (strcasecmp(tag, "PS2GUIPage") == 0) {
                        VIGUIPage *page = new VIGUIPage;
                        builder->SetCurrentGUIPage(page);
                        int columns = data.GetIntegerAttribute("gridWidth", 0);
                        int rows = data.GetIntegerAttribute("gridHeight", 0);
                        page->Init(builder->GetGenericRenderer(), columns, rows);
                        handler->PushXMLCallbackFunction(PageXMLHandler);
                    }
                } else {
                    data.GetCallbackType();
                }
            }
        }
    }
}
