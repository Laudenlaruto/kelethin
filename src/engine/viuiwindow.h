// VIUIWindow: the frame a window draws, with its title, its rows of text and its scroll bars; VIUITextScroll, a line of moving text.
#ifndef VIUIWINDOW_H
#define VIUIWINDOW_H

#include "viui.h"
#include "vistring.h"

enum VIUICOLOR { VIUICOLOR_NORMAL, VIUICOLOR_SELECTED, VIUICOLOR_2, VIUICOLOR_3 };

class VIUIWindow {
public:
    VIUIWindow();
    ~VIUIWindow();
    int Init(VIUI *ui, const VIVect2I &at, const VIVect2I &middle, int width, int rowCount, int flags);
    int Init(VIUI *ui, const VIVect2I &at, const VIVect2I &middle, const VIVect2I &size, int flags);
    void Free();
    void SetUiColors();
    void Open(bool now);
    void Close(bool now);
    int IsOpening() const;
    int IsOpen() const;
    int IsClosing() const;
    int IsClosed() const;
    void SetTitle(const char *text);
    void SetTitle(const unsigned short *text);
    int Draw();
    VIVect2I RowCenter(int row);

    // T makes a text of the kind the others take; the last form takes a row of the table of texts
    const unsigned short *T(const char *text);
    const unsigned short *T(const unsigned short *text);
    const unsigned short *T(unsigned short row);
    void Text(const unsigned short *text, int column, int row, VIUICOLOR color, unsigned int flags);
    void Text(const unsigned short *text, int column, int row, const VIColor32F &color, unsigned int flags);
    int TextBox(const unsigned short *text, int column, int row, int width, int rows, VIUICOLOR color, unsigned int flags);
    int TextBox(const unsigned short *text, int column, int row, int width, int rows, const VIColor32F &color, unsigned int flags);
    int CountLines(const unsigned short *text, int width);
    int TextWidth(const unsigned short *text);
    void DrawTextInternal(const unsigned short *text, int x, int y, const VIColor32F &color, unsigned int flags);
    void AppendEllipsis(unsigned short *text, int width);
    void CopyAsteriks(unsigned short *to, int size, int count);

    int TickR(int column, int row, bool pulse);
    int TickU(int column, int row, bool pulse);
    int TickD(int column, int row, bool pulse);
    void ResetTickPulse();
    float TickPulse() const;
    void DrawProgress(int column, int row, int width, float progress);
    void DrawFrame(int column, int row, int width, int rows, unsigned int flags);
    void DrawFrameVScroll(int column, int row, int width, int rows, float amount);
    void DrawHScroll(int column, int row, int width, float amount, unsigned int flags);
    void DrawVScroll(VIVect2I at, int height, float amount, unsigned int flags);

    // Inline functions of ours: the game has no copy of them.
    int RowHeight() const { return ui->font.GetHeight(ui->raster, ui->dictionary) - 4; }
    int Width() const { return size.x; }
    VIVect2I Corner() const { return VIVect2I(middle.x - (size.x >> 1), middle.y - (size.y >> 1)); }
    VIVect2I Middle() const { return middle; }
    VIVect2I End() const { return VIVect2I(middle.x + (size.x >> 1), middle.y + (size.y >> 1)); }
    float Amount() const { return openAmount; }

    VIUI *ui;                   // 0x000
    VIVect2I at;                // 0x004
    VIVect2I middle;            // 0x00C
    VIVect2I size;              // 0x014
    int titleHeight;            // 0x01C
    int rows;                   // 0x020
    int state;                  // 0x024
    float openAmount;           // 0x028: 0 closed, 1 open
    float openDirection;        // 0x02C: 1 opening, -1 closing
    char title[256];            // 0x030
    VIColor32F colors[3];       // 0x130: by VIUICOLOR
    long tickStart;             // 0x160
    int frame;                  // 0x168: 0 to 2
};

#endif
