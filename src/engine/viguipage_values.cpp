// VIGUIPage: its objects by name, and their values.
#include "viguipage.h"
#include "viguicombobox.h"
#include "viguitogglebutton.h"
#include "vistring.h"

extern "C" int strcmp(const char *a, const char *b);

// Behind all that are not deeper.
void VIGUIPage::AddGUIObject(VIGUIObject *object)
{
    if (object) {
        objects.Size();
        int depth = object->GetDepthLevel();
        ptrint i;
        for (i = objects.Begin(); i != objects.End(); i = objects.Next(i)) {
            VIGUIObject *other = objects[i];
            if (other && depth < other->GetDepthLevel())
                break;
        }
        objects.Insert(object, i);
    }
}

VIGUIObject *VIGUIPage::GetObjectByName(const char *name)
{
    for (ptrint i = objects.Begin(); i != objects.End(); i = objects.Next(i)) {
        VIGUIObject *object = objects[i];
        if (object) {
            const char *objectName = object->GetName();
            if (objectName && strcmp(name, objectName) == 0)
                return object;
        }
    }
    return 0;
}

const char *VIGUIPage::GetStringValue(const char *name)
{
    VIGUIObject *object = GetObjectByName(name);
    if (object) {
        GUIType type = object->GetGUIType();
        if (type == GUITYPE_TEXT || type == GUITYPE_COMBOBOX) {
            VIGUIStringDataModel *model = ((VIGUIText *)object)->GetStringDataModel();
            if (model)
                return model->GetString();
        }
    }
    return 0;
}

bool VIGUIPage::GetBoolValue(const char *name)
{
    VIGUIObject *object = GetObjectByName(name);
    if (object && object->GetGUIType() == GUITYPE_TOGGLE) {
        VIGUIToggleDataModel *model = ((VIGUIToggleButton *)object)->GetToggleDataModel();
        if (model)
            return model->GetToggleState();
    }
    return false;
}

void VIGUIPage::SetStringValue(const char *name, const char *value, bool wide)
{
    VIGUIObject *object = GetObjectByName(name);
    if (object) {
        GUIType type = object->GetGUIType();
        if (type == GUITYPE_TEXT || type == GUITYPE_COMBOBOX) {
            VIGUIStringDataModel *model = ((VIGUIText *)object)->GetStringDataModel();
            if (model)
                model->SetString(value);
            ((VIGUIText *)object)->ellipses = wide;
        } else if (type == GUITYPE_BUTTON) {
            VIGUIStringDataModel *model = ((VIGUIText *)object)->GetStringDataModel();
            if (model)
                model->SetString(value);
            ((VIGUIText *)object)->ellipses = wide;
        }
    }
}

void VIGUIPage::SetStringValue(const char *name, const unsigned short *value, bool wide)
{
    char narrow[1024];
    VIString::str16to8(narrow, sizeof(narrow), value);
    VIGUIObject *object = GetObjectByName(name);
    if (object) {
        GUIType type = object->GetGUIType();
        if (type == GUITYPE_TEXT || type == GUITYPE_COMBOBOX) {
            VIGUIStringDataModel *model = ((VIGUIText *)object)->GetStringDataModel();
            if (model)
                model->SetString(narrow);
            ((VIGUIText *)object)->ellipses = wide;
        } else if (type == GUITYPE_BUTTON) {
            VIGUIStringDataModel *model = ((VIGUIText *)object)->GetStringDataModel();
            if (model)
                model->SetString(narrow);
            ((VIGUIText *)object)->ellipses = wide;
        }
    }
}

void VIGUIPage::SetBoolValue(const char *name, bool value)
{
    VIGUIObject *object = GetObjectByName(name);
    if (object && object->GetGUIType() == GUITYPE_TOGGLE) {
        VIGUIToggleDataModel *model = ((VIGUIToggleButton *)object)->GetToggleDataModel();
        if (model)
            model->SetToggleState(value);
    }
}

void VIGUIPage::ClearComboValues(const char *name)
{
    VIGUIObject *object = GetObjectByName(name);
    if (object && object->GetGUIType() == GUITYPE_COMBOBOX)
        ((VIGUIComboBox *)object)->Clear();
}

void VIGUIPage::AddComboValue(const char *name, const char *value)
{
    VIGUIObject *object = GetObjectByName(name);
    if (object && object->GetGUIType() == GUITYPE_COMBOBOX)
        ((VIGUIComboBox *)object)->AddOption((char *)value);
}

void VIGUIPage::SetLabelTextColor(const char *name, VIColor32F color)
{
    VIGUIObject *object = GetObjectByName(name);
    if (object) {
        GUIType type = object->GetGUIType();
        if (type == GUITYPE_TEXT || type == GUITYPE_COMBOBOX)
            ((VIGUIText *)object)->SetTextColor(color);
    }
}
