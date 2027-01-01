// VIGUIPage: a page of the online part, with its objects in a grid the pad moves in.
#ifndef VIGUIPAGE_H
#define VIGUIPAGE_H

#pragma interface

#include "vicontainers.h"
#include "viguiobject.h"

class VIGUISelectionGrid {
public:
    VIGUISelectionGrid();
    void Init(int newWidth, int newHeight);
    void AddObject(VIGUIObject *object, int x, int y);
    void SelectObject(const char *name);
    VIGUIObject *GetSelectedObject();
    int HandleKeyPress(int key);

    int width;                  // 0x00
    int height;                 // 0x04
    int column;                 // 0x08: the selected one
    int row;                    // 0x0C
    VIGUIObject ***cells;       // 0x10: [column][row]

    virtual ~VIGUISelectionGrid();      // the table is at 0x14
};

class VIGUIPage {
public:
    VIGUIPage();
    VIGUIPage(const char *name);
    void InternalInit();
    void Init(VIWndGenericRenderer *newRenderer, int width, int height);
    void SetName(const char *newName);
    const char *GetName();
    void AddGUIObject(VIGUIObject *object);
    void AddGUIObject(VIGUIObject *object, int column, int row);
    VIGUIObject *GetObjectByName(const char *name);
    void SelectObject(const char *name);
    void SetSelector(VIGUIObject *object);
    void SetSelectorX(short x);
    void SetSelectorY(short y);
    const char *GetStringValue(const char *name);
    void SetStringValue(const char *name, const char *value, bool wide);
    void SetStringValue(const char *name, const unsigned short *value, bool wide);
    bool GetBoolValue(const char *name);
    void SetBoolValue(const char *name, bool value);
    void AddComboValue(const char *name, const char *value);
    void ClearComboValues(const char *name);
    void SetLabelTextColor(const char *name, VIColor32F color);
    void Render();

    char name[64];              // 0x00
    VIList<VIGUIObject *> objects;  // 0x40
    VIGUISelectionGrid grid;    // 0x4C
    VIWndGenericRenderer *renderer; // 0x64
    VIGUIObject *selector;      // 0x68: moves to the selected object
    short selectorX;            // 0x6C
    short selectorY;            // 0x6E
    float alpha;                // 0x70
    float alphaStep;            // 0x74

    virtual ~VIGUIPage();       // the table is at 0x78
    virtual void OnKeyUp(int key);
    virtual void OnKeyDown(int key);
    virtual void OnMessage(VIWnd *from, int message, ptrint a, ptrint b);
};

#ifdef VIGUISELECTIONGRID_INLINE        // viguipage_ctor.cpp: retail expands it there
inline VIGUISelectionGrid::VIGUISelectionGrid()
{
    cells = 0;
    column = 0;
    row = 0;
}
#endif

#ifdef VIGUIPAGE_INLINE         // viguipage_add.cpp, _init.cpp, _input.cpp, _render.cpp: retail expands them there
extern "C" void *memset(void *to, int value, __SIZE_TYPE__ size);

inline VIGUISelectionGrid::~VIGUISelectionGrid()
{
    if (cells) {
        for (int i = 0; i < width; i++) {
            if (cells[i])
                delete[] cells[i];
            cells[i] = 0;
        }
        if (cells)
            delete[] cells;
    }
    width = -1;
    height = -1;
    column = 0;
    row = 0;
    cells = 0;
}

inline void VIGUISelectionGrid::Init(int newWidth, int newHeight)
{
    width = newWidth;
    height = newHeight;
    cells = new VIGUIObject **[newWidth];
    for (int i = 0; i < width; i++) {
        cells[i] = new VIGUIObject *[height];
        memset(cells[i], 0, height * sizeof(VIGUIObject *));
    }
}

inline VIGUIObject *VIGUISelectionGrid::GetSelectedObject()
{
    VIGUIObject *object = 0;
    if (cells)
        object = cells[column][row];
    return object;
}

inline void VIGUISelectionGrid::AddObject(VIGUIObject *object, int x, int y)
{
    if (x >= 0 && x < width && y >= 0 && y < height && cells) {
        cells[x][y] = object;
        if (x == column && y == row)
            object->SetSelected(true);
    }
}

inline void VIGUIPage::AddGUIObject(VIGUIObject *object)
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
#endif

#endif
