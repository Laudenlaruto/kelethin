// VIWndDnas: its windows when it comes up, and the picture behind them.
#include "viwnddnas.h"

extern "C" {
void *memset(void *to, int value, __SIZE_TYPE__ size);
int VIHashResourceID(const char *name);
}

void VIWndDnas::OnMessage(VIWnd *from, int message, ptrint value, ptrint extra)
{
    if (message == 295) {
        if ((VIWnd *)extra == this && (VIWnd *)value != &this->message) {
            bar.Init(UI(), VIVect2I(0, 350), VIVect2I(304, 360), 440, 1, 0);
            bar.Open(true);
            window.Close(true);
            window.Init(UI(), VIVect2I(0, 0), VIVect2I(320, 246), 470, 5, 0);
            window.Open(false);
            window.SetTitle(UI()->GetString(761));
            box.Init(UI(), VIVect2I(0, 0), VIVect2I(320, 246), 480, 6, 0);
            box.Open(false);
            box.SetTitle(UI()->GetString(767));
            failed = 0;
            memset(&status, 0, sizeof(status));
        }
    } else {
        VIWnd::OnMessage(from, message, value, extra);
    }
}

void VIWndDnas::DrawFakeSplashInterface()
{
    VIUI *ui = UI();
    VIColor32F white(1.0f, 1.0f, 1.0f, 1.0f);
    VIColor32F yellow(1.0f, 1.0f, 0.0f, 1.0f);
    VIVect2I at;
    ui->Blit(VIHashResourceID("c:\\tmp\\srs\\conbk00.tga"), VIVect2I(0, 0), VIALPHABLEND_NONE, 1.0f, 0);
    ui->Blit(VIHashResourceID("c:\\tmp\\srs\\conbk10.tga"), VIVect2I(320, 0), VIALPHABLEND_NONE, 1.0f, 0);
}

const unsigned short *VIWndDnas::DnasErrorString(sceDNAS2Status *status)
{
    unsigned short line[256];
    bool withHint = true;
    line[0] = 0;
    switch (status->sub_code) {
    case -9999:
        VIString::strcpy16(line, sizeof(line), UI()->GetString(1625));
        break;
    case 0:
        VIString::strcpy16(line, sizeof(line), UI()->GetString(786));
        break;
    case -101:
        VIString::strcpy16(line, sizeof(line), UI()->GetString(1636));
        withHint = false;
        break;
    case -102:
        VIString::strcpy16(line, sizeof(line), UI()->GetString(1637));
        break;
    case -103:
        VIString::strcpy16(line, sizeof(line), UI()->GetString(1637));
        break;
    case -104:
        VIString::strcpy16(line, sizeof(line), UI()->GetString(1638));
        break;
    case -105:
        VIString::strcpy16(line, sizeof(line), UI()->GetString(1639));
        withHint = false;
        break;
    case -106:
        VIString::strcpy16(line, sizeof(line), UI()->GetString(1640));
        withHint = false;
        break;
    case -107:
        VIString::strcpy16(line, sizeof(line), UI()->GetString(1640));
        withHint = false;
        break;
    case -108:
        VIString::strcpy16(line, sizeof(line), UI()->GetString(1640));
        withHint = false;
        break;
    case -701:
    case -703:
        VIString::strcpy16(line, sizeof(line), UI()->GetString(1645));
        break;
    case -201:
    case -202:
    case -203:
    case -204:
        VIString::strcpy16(line, sizeof(line), UI()->GetString(1641));
        break;
    case -401:
        VIString::strcpy16(line, sizeof(line), UI()->GetString(1642));
        break;
    case -402:
        VIString::strcpy16(line, sizeof(line), UI()->GetString(1643));
        break;
    case -403:
        VIString::strcpy16(line, sizeof(line), UI()->GetString(1643));
        break;
    case -404:
        VIString::strcpy16(line, sizeof(line), UI()->GetString(1642));
        break;
    case -601:
        VIString::strcpy16(line, sizeof(line), UI()->GetString(1644));
        withHint = false;
        break;
    case -610:
    case -611:
    case -612:
    case -613:
    case -614:
    case -615:
    case -616:
    case -617:
    case -618:
    case -619:
    case -620:
    case -621:
    case -622:
    case -623:
    case -624:
    case -625:
        VIString::strcpy16(line, sizeof(line), UI()->GetString(1644));
        withHint = false;
        break;
    default:
        VIString::strcpy16(line, sizeof(line), UI()->GetString(1646));
        break;
    }
    if (status->sub_code == -9999)
        VIString::strcpy16(errorText, sizeof(errorText), UI()->GetString(1671));
    else
        VIString::snprintf16(errorText, sizeof(errorText), UI()->GetString(1647), status->sub_code);
    VIString::strcat16(errorText, sizeof(errorText), "\n\n");
    VIString::strcat16(errorText, sizeof(errorText), line);
    if (withHint)
        VIString::strcat16(errorText, sizeof(errorText), "\n\nPlease write down the error code number, and contact SCEA at 1-866-466-5333 or via SCEA's website, www.us.playstation.com.");
    return errorText;
}
