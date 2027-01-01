// VIUITextScroll::TextScroll: a line that moves when it is wider than the window.
#include "viuitextscroll.h"
#include "viraster_class.h"

int VIUITextScroll::TextScroll(const unsigned short *text, const VIColor32F &color, int flags)
{
    VIVect2I at = Middle();
    int y = at.y - 2;
    if (ui) {
        int width = TextWidth(text);
        VIVect2I viewport[2];
        ui->raster->GetViewport(viewport[0].x, viewport[0].y, viewport[1].x, viewport[1].y);
        if (width > visibleWidth) {
            switch (style) {
            case SCROLL_ONE_WAY:
                if (on || offset != visibleWidth)
                    offset -= 2;
                if (offset + width < 0 || offset > visibleWidth)
                    offset = visibleWidth;
                break;
            case SCROLL_BOTH_WAYS: {
                if (offset + width <= visibleWidth) {
                    wait--;
                    if (wait <= 0) {
                        direction = 1;
                        wait = 30;
                    } else {
                        direction = 0;
                    }
                } else if (offset >= 0) {
                    wait--;
                    if (!on) {
                        direction = 0;
                        wait = 30;
                    } else if (wait <= 0) {
                        Turn(30, -1);
                    } else {
                        direction = 0;
                    }
                }
                if (direction > 0)
                    offset += 2;
                else if (direction < 0)
                    offset -= 2;
                int least = visibleWidth - width;
                least = offset < least ? least : offset;
                offset = least > 0 ? 0 : least;
                break;
            }
            }
            VIRaster *raster = ui->raster;
            raster->Viewport(Corner().x, Corner().y, End().x, End().y);
            int x = 0;
            int length = VIString::strlen16(text);
            int parts = length / 64 + 1;
            for (int i = 0; i < parts; i++) {
                unsigned short part[65];
                VIString::strncpy16(part, sizeof(part), &text[i * 64], 64);
                DrawTextInternal(part, offset + x, 23, color, flags);
                x += TextWidth(part);
            }
            ui->raster->Viewport(viewport[0].x, viewport[0].y, viewport[1].x, viewport[1].y);
        } else {
            direction = 1;
            wait = 30;
            offset = 0;
            if (flags & 8) {
                int length = TextWidth(text);
                DrawTextInternal(text, Middle().x - (length >> 1), y, color, flags);
            } else if (flags & 16) {
                int length = TextWidth(text);
                DrawTextInternal(text, Corner().x + visibleWidth - length, y, color, flags);
            } else {
                DrawTextInternal(text, Corner().x, y, color, flags);
            }
        }
        return 0;
    }
    return -1;
}
