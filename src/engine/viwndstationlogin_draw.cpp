// VIWndStationLogin::OnDrawSelf.
#include "viwndstationlogin.h"

void VIWndStationLogin::OnDrawSelf()
{
    VIUI *ui = UI();
    VIFont &font = ui->font;
    VIColor32F normal(0.0f, 0.0f, 0.0f, window.Amount());
    VIColor32F bright(10 / 255.0f, 50 / 255.0f, 70 / 255.0f, 1.0f);
    VIVect2I at;

    ui->Begin2D();
    ui->BlitRect((VIUITexId)0x20, VIVect2I(-1, -1), VIVect2I(641, 449), VIALPHABLEND_3, 1.0f);
    window.Draw();
    font.SetTextColor(normal);
    ui->PrintCentered("Station Login", window.RowCenter(0).x, window.RowCenter(0).y, 3);

    at.Set(window.Corner().x + 40, window.RowCenter(2).y);
    if (item == 0) {
        font.SetTextColor(bright);
        ui->BlitEx((VIUITexId)0x59, VIVect2I(at.x - 18, at.y - 5), VIALPHABLEND_3, window.Amount(), 0);
    } else {
        font.SetTextColor(normal);
    }
    ui->PrintCentered("Login:", at.x, at.y, 1);
    at.x += 100;
    ui->PrintCentered(login, at.x, at.y, 1);

    at.Set(window.Corner().x + 40, window.RowCenter(3).y);
    if (item == 1) {
        font.SetTextColor(bright);
        ui->BlitEx((VIUITexId)0x59, VIVect2I(at.x - 18, at.y - 5), VIALPHABLEND_3, window.Amount(), 0);
    } else {
        font.SetTextColor(normal);
    }
    ui->PrintCentered("Password:", at.x, at.y, 1);
    at.x += 100;
    ui->PrintCentered(password, at.x, at.y, 1);

    at.Set(window.Corner().x + 40, window.RowCenter(4).y);
    if (item == 2) {
        font.SetTextColor(bright);
        ui->BlitEx((VIUITexId)0x59, VIVect2I(at.x - 18, at.y - 5), VIALPHABLEND_3, window.Amount(), 0);
    } else {
        font.SetTextColor(normal);
    }
    ui->PrintCentered("Connect", at.x, at.y, 1);

    font.SetTextColor(normal);
    at = window.RowCenter(6);
    at.x = window.Corner().x + 40;
    at.y -= 4;
    ui->Blit((VIUITexId)0x42, VIVect2I(at.x, at.y - 6));
    ui->Print(at.x + 20, at.y - 10, ui->GetString(0xD4));
    ui->End2D();
}
