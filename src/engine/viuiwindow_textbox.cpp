// VIUIWindow::TextBox: a text broken into lines at its spaces.
#include "viuiwindow.h"

// The middle of a row of the window: the text of viuiwindow_tick.cpp, where its own function is; here it is expanded.
inline VIVect2I VIUIWindow::RowCenter(int row)
{
    VIVect2I at;
    int step = ui->TextHeight() - 4;
    at.x = middle.x;
    at.y = middle.y - (size.y >> 1);
    at.x -= 8;
    at.y += titleHeight + step * row + 5;
    return at;
}

// Returns how many lines it drew. The high byte of flags is the first line to draw; flags -1: only count them.
int VIUIWindow::TextBox(const unsigned short *text, int column, int row, int width, int rows, const VIColor32F &color, unsigned int flags)
{
    int step = ui->TextHeight() - 4;
    VIVect2I at(Corner().x + column, RowCenter(row).y - 4);
    VIVect2I box(width, rows * step);
    if (flags != -1 && flags & 4)
        DrawFrame(column, row, width, rows, flags);
    const unsigned short *start = text;
    int lineWidth = 0;
    int i = 0;
    int space = 0;
    int fits = 0;
    int first = flags == -1 ? 0 : flags >> 24;
    int drawn = 0;
    int number = 0;
    unsigned short line[256];
    while (text[i]) {
        if (text[i] == '\n') {
            int length = &text[i] - start;
            if (flags != -1 && flags & 0x80)
                CopyAsteriks(line, sizeof(line), length);
            else
                VIString::strncpy16(line, sizeof(line), start, length);
            line[length] = 0;
            if (flags != -1 && flags & 2 && drawn + 1 == rows && VIString::strlen16(&text[i + 1]))
                AppendEllipsis(line, box.x);
            if (number >= first) {
                if (flags != -1) {
                    if (flags & 8)
                        DrawTextInternal(line, at.x + (box.x >> 1) - (TextWidth(line) >> 1), RowCenter(row + drawn).y, color, flags);
                    else if (flags & 16)
                        DrawTextInternal(line, at.x + box.x - TextWidth(line), RowCenter(row + drawn).y, color, flags);
                    else
                        DrawTextInternal(line, at.x, RowCenter(row + drawn).y, color, flags);
                }
                drawn++;
            }
            number++;
            i++;
            start = &text[i];
            space = 0;
            fits = 0;
            if (drawn >= rows)
                break;
        } else {
            int length = &text[i] - start;
            if (flags != -1 && flags & 0x80)
                CopyAsteriks(line, sizeof(line), length);
            else
                VIString::strncpy16(line, sizeof(line), start, length);
            line[length] = 0;
            int before = lineWidth;
            lineWidth = TextWidth(line);
            if (lineWidth >= box.x - 8) {
                if (space) {
                    int length = &text[space + 1] - start;
                    if (flags != -1 && flags & 0x80)
                        CopyAsteriks(line, sizeof(line), length);
                    else
                        VIString::strncpy16(line, sizeof(line), start, length);
                    line[length] = 0;
                    i = space + 1;
                    start = &text[i];
                } else {
                    int length = &text[fits] - start;
                    if (flags != -1 && flags & 0x80)
                        CopyAsteriks(line, sizeof(line), length);
                    else
                        VIString::strncpy16(line, sizeof(line), start, length);
                    line[length] = 0;
                    int over = i - fits;    // how many characters do not fit
                    i -= over;
                    start = &text[fits];
                }
                if (flags != -1 && flags & 2 && drawn + 1 == rows && VIString::strlen16(start))
                    AppendEllipsis(line, box.x);
                if (number >= first) {
                    if (flags != -1) {
                        if (flags & 8)
                            DrawTextInternal(line, at.x + (box.x >> 1) - (TextWidth(line) >> 1), RowCenter(row + drawn).y, color, flags);
                        else if (flags & 16)
                            DrawTextInternal(line, at.x + box.x - TextWidth(line), RowCenter(row + drawn).y, color, flags);
                        else
                            DrawTextInternal(line, at.x, RowCenter(row + drawn).y, color, flags);
                    }
                    drawn++;
                }
                number++;
                if (drawn >= rows)
                    break;
                space = 0;
                fits = 0;
            } else {
                if (before != lineWidth)
                    fits = i;
                if (text[i] == ' ')
                    space = i;
                i++;
            }
        }
    }
    int length = &text[i] - start;
    if (length) {
        if (flags != -1 && flags & 0x80)
            CopyAsteriks(line, sizeof(line), length);
        else
            VIString::strncpy16(line, sizeof(line), start, length);
        line[length] = 0;
        if (number >= first) {
            if (flags != -1) {
                if (flags & 8)
                    DrawTextInternal(line, at.x + (box.x >> 1) - (TextWidth(line) >> 1), RowCenter(row + drawn).y, color, flags);
                else if (flags & 16)
                    DrawTextInternal(line, at.x + box.x - TextWidth(line), RowCenter(row + drawn).y, color, flags);
                else
                    DrawTextInternal(line, at.x, RowCenter(row + drawn).y, color, flags);
            }
            drawn++;
        }
    }
    return drawn;
}
