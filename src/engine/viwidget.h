// VIWidget: a button, an input field, a checkbox or a list in a window.
#ifndef VIWIDGET_H
#define VIWIDGET_H

#include "viui.h"

enum VIWidgetType { WIDGET_NONE, WIDGET_BUTTON, WIDGET_EDIT, WIDGET_CHECKBOX, WIDGET_COMBO };

// VIWidget::flags
enum { WIDGET_HIDDEN = 1, WIDGET_NUMBERS = 2, WIDGET_CENTERED = 4 };

class VIWidget {
public:
    VIWidget();
    VIVect2I TickPos(VIUI *ui) const;
    void Render(VIUI *ui, int focus);
    void RenderOverlay(VIUI *ui);
    ~VIWidget();
    int InitButton(const unsigned short *text, VIVect2I at, int newWidth, unsigned int id);
    int InitEdit(const unsigned short *text, int newLabelEnd, VIVect2I at, int newWidth, unsigned int id);
    int InitCheckbox(const unsigned short *text, int newLabelEnd, VIVect2I at);
    int InitCombo(const unsigned short *text, int newLabelEnd, VIVect2I at, int newWidth, const unsigned short **newOptions, int newCount, int selected);
    int InitCombo(const unsigned short *text, int newLabelEnd, VIVect2I at, int newWidth, int newFirst, int last, int selected);
    void Free();
    void Reset();
    int Type() const;
    const unsigned short *Label() const;
    void SetLabel(const unsigned short *text);
    const unsigned short *Value() const;
    void SetValue(const unsigned short *text);
    int State() const;
    void SetState(int newState);
    int OptionCount() const;
    int Selection() const;
    void SetSelection(int option);
    int ListSelection() const;
    void SetListSelection(int option);
    int Error() const;
    void SetError(int newError);
    unsigned short *FitString(VIUI *ui, const unsigned short *text, int width, int hidden);

    VIWidgetType type;          // 0x00
    unsigned short label[32];   // 0x04
    VIVect2I location;          // 0x44
    int width;                  // 0x4C
    int labelEnd;               // 0x50: right end of the label if it is negative
    unsigned short *value;      // 0x54
    int state;                  // 0x58: checked, or the option that is chosen
    int error;                  // 0x5C
    unsigned int flags;         // 0x60
    int rows;                   // 0x64: of the open list
    int selection;              // 0x68: in the open list
    int top;                    // 0x6C
    int glow;                   // 0x70: 0 to 30
#if defined(VIWIDGET_OPTIONS) && !defined(FAYDARK_PC)   // viwidget_init.cpp: with the union its stores stand in another order
    const unsigned short **options; // 0x74: with WIDGET_NUMBERS the first number
#else
    union {
        const unsigned short **options;     // 0x74
        int first;              // with WIDGET_NUMBERS
    };
#endif
    int count;                  // 0x78
};

#endif
