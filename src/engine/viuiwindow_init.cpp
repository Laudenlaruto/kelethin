// VIUIWindow: Init, its colors and the pulse of the arrows.
#include "viuiwindow.h"
#include "vitimer.h"

extern "C" float sinf(float x);

class VIRaster;
class VIDictionary;

int VIUIWindow::Init(VIUI *newUI, const VIVect2I &newAt, const VIVect2I &newMiddle, int width, int rowCount, int newFlags)
{
    ui = newUI;
    int rowHeight = ui->font.GetHeight(ui->raster, ui->dictionary) - 4;
    at = newAt;
    middle = newMiddle;
    size.x = width;
    titleHeight = 18;
    size.y = rowCount * rowHeight + 36;
    rows = rowCount;
    frame = newFlags;
    SetUiColors();
    state = 1;
    return 0;
}

int VIUIWindow::Init(VIUI *newUI, const VIVect2I &newAt, const VIVect2I &newMiddle, const VIVect2I &newSize, int newFlags)
{
    ui = newUI;
    ui->font.GetHeight(ui->raster, ui->dictionary);
    at = newAt;
    middle = newMiddle;
    size = newSize;
    titleHeight = 0;
    rows = 0;
    frame = newFlags;
    SetUiColors();
    state = 1;
    return 0;
}

// Between 0 and 1, slower while the window opens.
float VIUIWindow::TickPulse() const
{
    float amount = 1.0f - openAmount;
    amount = 1.0f - amount * amount;
    float phase = (VITimer::GetTime() - tickStart) * 0.01f;
    if (phase > 6.2831853f)
        phase -= 6.2831853f;
    return amount * (sinf(phase + 1.5707963f) * 0.5f + 0.5f);
}

void VIUIWindow::SetUiColors()
{
    colors[0] = VIColor32F(0.0f, 0.0f, 0.0f, 1.0f);
    colors[1] = VIColor32F(10 / 255.0f, 50 / 255.0f, 70 / 255.0f, 1.0f);
    colors[2] = VIColor32F(0.4f, 0.4f, 0.4f, 1.0f);
}
