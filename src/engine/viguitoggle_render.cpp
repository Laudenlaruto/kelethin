// VIGUIToggleButton: Render.
#include "vistation.h"
#include "viguitogglebutton.h"

void VIGUIToggleButton::Render(float alpha)
{
    if (renderer) {
        VIStation *station = (VIStation *)renderer->GetAppPtr();
        VIUI *ui = &station->ui;
        if (station) {
            VIGUIToggleDataModel *toggle = Switch();
            if (toggle) {
                VIGUIObject::Render(1.0f);
                int markX = x + imageX;
                int markY = y + imageY;
                if (toggle->GetToggleState() && HasMark())
                    ui->Blit(mark, VIVect2I(markX, markY));
            }
        }
    }
}
