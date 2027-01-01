// srs/VIGUIObject: the constructor, Initialize, FillRectangle and the small members.
#include "vistation.h"
#include "vimaterial.h"
#include "viraster_class.h"

extern "C" {
void *memset(void *p, int c, __SIZE_TYPE__ size);
char *strncpy(char *to, const char *from, __SIZE_TYPE__ size);
}

void VIGUIObject::FillRectangle(const VIVect2I *corners, const VIColor32F *color, VIAlphaBlendMode mode)
{
    VIStation *station = (VIStation *)renderer->GetAppPtr();
    if (!station)
        return;
    VIRaster *raster = &station->Raster();
    if (!raster)
        return;
    if (m_alphaFillMaterial == -1) {
        m_alphaFillMaterial = raster->CreateMaterial(1);
        if (m_alphaFillMaterial < 0)
            return;
        VIMaterial *material = raster->Material(m_alphaFillMaterial);
        material->InitSolidFill();
        material->SetLayerBlendMode(0, VIALPHABLEND_3);
        if (m_alphaFillMaterial == -1)
            return;
    }
    raster->SetMaterial(m_alphaFillMaterial);
    VIVect2I second(corners[1].x, corners[0].y);
    VIVect2I fourth(corners[0].x, corners[1].y);
    raster->BeginTriFan();
    raster->Color(*color);
    raster->Vertex(corners[0]);
    raster->Vertex(second);
    raster->Vertex(corners[1]);
    raster->Vertex(fourth);
    raster->EndTriFan();
}

VIGUIObject::VIGUIObject(const char *newName, GUIType newType, VIWndGenericRenderer *newRenderer, VIGUIDataStore *newStore)
{
    Initialize();
    SetName(newName);
    SetGUIType(newType);
    SetGUIRenderer(newRenderer);
    SetGUIDataStore(newStore);
}

void VIGUIObject::SetName(const char *newName)
{
    if (newName)
        strncpy(name, newName, 31);
}

void VIGUIObject::SetBGColor(VIColor32F color)
{
    background = color;
}

void VIGUIObject::CleanUp()
{
    m_alphaFillMaterial = -1;
}

void VIGUIObject::SetSize(short newWidth, short newHeight)
{
    width = newWidth;
    height = newHeight;
}

void VIGUIObject::SetButtonPosition(short newX, short newY)
{
    buttonX = newX;
    buttonY = newY;
}

void VIGUIObject::SetImageOffset(short newX, short newY)
{
    imageX = newX;
    imageY = newY;
}

void VIGUIObject::SetAlpha(float newAlpha)
{
    alpha = newAlpha;
    restAlpha = newAlpha;
}

void VIGUIObject::SetPosition(short newX, short newY)
{
    x = newX;
    restX = newX;
    y = newY;
}
