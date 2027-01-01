// VIWidget: where its tick stands, and cutting a text to a width.
#include "vifont.h"
#include "viuiwindow.h"
#include "viwidget.h"

VIVect2I VIWidget::TickPos(VIUI *ui) const
{
    VIVect2I offset(-22, 6);
    switch (type) {
    case WIDGET_BUTTON:
        return location + offset;
    case WIDGET_EDIT:
    case WIDGET_CHECKBOX:
    case WIDGET_COMBO:
        if (labelEnd < 0) {
            int width = ui->font.GetStringWidth(ui->raster, ui->dictionary, label);
            return VIVect2I(location.x + labelEnd - width, location.y) + offset;
        }
        return VIVect2I(labelEnd, location.y) + offset;
    default:
        return VIVect2I(0, 0);
    }
}

static unsigned short sFitString[128];

unsigned short *VIWidget::FitString(VIUI *ui, const unsigned short *text, int width, int hidden)
{
    if (!text) {
        sFitString[0] = 0;
        return sFitString;
    }
    VIString::strcpy16(sFitString, sizeof(sFitString), text);
    int length = VIString::strlen16(sFitString);
    while (ui->font.GetStringWidth(ui->raster, ui->dictionary, sFitString) > width) {
        length--;
        sFitString[length] = 0;
    }
    if (hidden) {
        for (int i = 0; i < length; i++)
            sFitString[i] = '*';
    }
    return sFitString;
}
