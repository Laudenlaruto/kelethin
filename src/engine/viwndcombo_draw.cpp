// VIWndCombo::OnDrawSelf.
#include "viwidget.h"
#include "viwndcombo.h"

void VIWndCombo::OnDrawSelf()
{
    VIUI *ui = mUI;

    ui->Begin2D();
    widget->RenderOverlay(ui);
    ui->End2D();
}
