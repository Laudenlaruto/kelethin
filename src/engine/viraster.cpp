// Small members of srs/VIRaster_2 to VIRaster_5.
#pragma implementation "viraster_class.h"
#define VIRASTER_INLINE_SET
#include "viraster.h"
#include "gsdbuffer.h"

extern "C" {
void sceVu0CopyMatrix(void *dst, const void *src);
void *memcpy(void *, const void *, __SIZE_TYPE__);
}
void VIEEDMASync(int n);

// Scratchpad layout used by the microprograms.
// PC64: addresses in the PS2's scratchpad
#define SPR_MODELVIEW ((VIMatrix44 *)0x70000000)
#define SPR_PROJECTION ((VIMatrix44 *)0x70000040)
#define SPR_AMBIENT ((VIColor32F *)0x700001E0)
#define SPR_STATIC_LIGHTING ((VIColor32F *)0x70000200)
#define SPR_LIGHT_ON ((char *)0x70000222)
#define NUM_DIR_LIGHTS 0

int VIRaster::Close()
{
    VIEEDMASync(1);
    return Clear() < 0 ? -1 : 0;
}

int VIRaster::Reset()
{
    VIEEDMASync(1);
    if (Clear() < 0)
        return -1;
    return Init() < 0 ? -1 : 0;
}

int VIRaster::SetScreenResolution(int width, int height)
{
    if (width != 640 || height != 448)
        return -1;
    return 0;
}

const VIMatrix44 &VIRaster::GetModelView() const
{
    return *SPR_MODELVIEW;
}

int VIRaster::SetModelView(const VIMatrix44 &m)
{
    sceVu0CopyMatrix(SPR_MODELVIEW, &m);
    lightsDirty = 1;
    matrixDirty = 1;
    return 0;
}

const VIMatrix44 &VIRaster::GetProjection() const
{
    return *SPR_PROJECTION;
}

int VIRaster::SetProjection(const VIMatrix44 &m)
{
    sceVu0CopyMatrix(SPR_PROJECTION, &m);
    lightsDirty = 1;
    matrixDirty = 1;
    return 0;
}

int VIRaster::SetPreTranslations(int count, VIVect3 *t, const VIVect3 &o)
{
    origin = o;
    preTranslated = 1;
    memcpy(translations, t, count * sizeof(VIVect3));
    return 0;
}

int VIRaster::GetViewport(int &left, int &top, int &right, int &bottom) const
{
    left = viewX;
    top = viewY;
    right = viewX + viewWidth - 1;
    bottom = viewY + viewHeight - 1;
    return 0;
}

int VIRaster::End2D()
{
    building = 0;
    Restore2D();
    return 0;
}

int VIRaster::UV(const VIVect2 &v)
{
    uv = v;
    return 0;
}

int VIRaster::Normal(const VIVect3 &n)
{
    normal = n;
    return 0;
}

int VIRaster::Color(const VIColor32F &c)
{
    color = c;
    return 0;
}

VIPrimBuffer *VIRaster::PrimBuffer(int i)
{
    return primBuffers[i];
}

int VIRaster::SharePrimBuffer(int i)
{
    primBuffers[i]->users++;
    return 0;
}

VIColorBuffer *VIRaster::ColorBuffer(int i)
{
    return colorBuffers[i];
}

int VIRaster::ShareColorBuffer(int i)
{
    colorBuffers[i]->users++;
    return 0;
}

VISurface *VIRaster::Surface(int i)
{
    return surfaces[i];
}

int VIRaster::ShareSurface(int i)
{
    surfaces[i]->users++;
    return 0;
}

VIMaterial *VIRaster::Material(ptrint index)
{
    return (VIMaterial *)index;
}

int VIRaster::ShareMaterial(ptrint material)
{
    ((VIMaterial *)material)->users++;
    return 0;
}

int VIRaster::MaterialHasDepthSort(ptrint material)
{
    return ((VIMaterial *)material)->layers[0].blendMode == 0;
}

int VIRaster::SetSolidFillMaterial()
{
    return SetMaterial(solidFillMaterial) < 0 ? -1 : 0;
}

int VIRaster::SetSolidFillUIMaterial()
{
    return SetMaterial(solidFillUIMaterial) < 0 ? -1 : 0;
}

int VIRaster::SetSolidFillUIAVGMaterial()
{
    return SetMaterial(solidFillUIAVGMaterial) < 0 ? -1 : 0;
}

int VIRaster::SetWireframeMaterial()
{
    return SetMaterial(wireframeMaterial) < 0 ? -1 : 0;
}

int VIRaster::SetPortalMaterial()
{
    return SetMaterial(portalMaterial) < 0 ? -1 : 0;
}

int VIRaster::SetWireframe(int enable)
{
    wireframe = enable;
    SetOverrideMaterial();
    return 0;
}

int VIRaster::SetSolidFill(int enable)
{
    solidFill = enable;
    SetOverrideMaterial();
    return 0;
}

int VIRaster::GetMaterialPalSize(int pal)
{
    return materialPals[pal]->materials.size;
}

int VIRaster::GetWidth(int font, char c)
{
    return fonts[font]->GetWidth(c) + 1;
}

int VIRaster::GetWidth(int font, unsigned short c)
{
    return fonts[font]->GetWidth(c) + 1;
}

int VIRaster::GetStringWidth(int font, const char *s)
{
    return fonts[font]->GetStringWidth(s, 1);
}

int VIRaster::GetStringWidth(int font, const unsigned short *s)
{
    return fonts[font]->GetStringWidth(s, 1);
}

int VIRaster::GetPointSize(int font)
{
    return fonts[font]->height;
}

int VIRaster::SetMultiTexture(int enable)
{
    multiTexture = enable;
    return 0;
}

int VIRaster::SetTime(long t)
{
    time = t;
    return 0;
}

int VIRaster::SetAmbient(const VIColor32F &c)
{
    *SPR_AMBIENT = c;
    lightsDirty = 1;
    return 0;
}

int VIRaster::EnableDirLight(int i, int enable)
{
    SPR_LIGHT_ON[i] = enable;
    lightsDirty = 1;
    return 0;
}

// There are no directional lights: the loop runs zero times, but it separates the calls in EnableAllLights().
int VIRaster::EnableAllDirLights(int enable)
{
    for (int i = 0; i < NUM_DIR_LIGHTS; i++)
        SPR_LIGHT_ON[i] = enable;
    lightsDirty = 1;
    return 0;
}

int VIRaster::EnablePointLight(int i, int enable)
{
    SPR_LIGHT_ON[i] = enable;
    lightsDirty = 1;
    return 0;
}

int VIRaster::EnableAllLights(int enable)
{
    EnableAmbient(enable);
    EnableSunLight(enable);
    EnableAllDirLights(enable);
    return EnableAllPointLights(enable);
}

int VIRaster::SetStaticLighting(const VIColor32F &c)
{
    *SPR_STATIC_LIGHTING = c;
    return 0;
}

const VIColor32F &VIRaster::GetStaticLighting() const
{
    return *SPR_STATIC_LIGHTING;
}

void VIRaster::SetZBias(int bias)
{
    if (bias > 0)
        zBias = bias * 166.0f;
    else
        zBias = 0.0f;
    CalcClipToScreen();
    lightsDirty = 1;
}

long VIRaster::GetZBufferReg() const
{
    return DBuffer.draw1[0].zbuffer.value;
}
