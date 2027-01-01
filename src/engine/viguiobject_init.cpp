// VIGUIObject::Initialize.
#define VIGUIOBJECT_INLINE
#include "viguiobject.h"

extern "C" void *memset(void *p, int c, __SIZE_TYPE__ size);

void VIGUIObject::Initialize()
{
    memset(name, 0, 31);
    type = GUITYPE_OBJECT;
    renderer = 0;
    model = 0;
    store = 0;
    SetPosition(0, 0);
    targetX = 0;
    selectedX = 0;
    buttonY = buttonX = -1;
    selectEffect = SELECTEFFECT_NONE;
    depthLevel = 0;
    selected = 0;
    texture = VIUITEX_0;
    rollTexture = VIUITEX_0;
    capTexture = VIUITEX_0;
    textureID = 0;
    rollTextureID = 0;
    tileSet = TILESET_NONE;
    tileType = TILETYPE_NONE;
    SetSize(-1, -1);
    SetImageOffset(0, 0);
    SetAlpha(1.0f);
    targetAlpha = 1.0f;
    restAlpha = 1.0f;
    selectedAlpha = 1.0f;
    alphaStep = 0.01f;
    memset(&background, 0, sizeof(background));
}
