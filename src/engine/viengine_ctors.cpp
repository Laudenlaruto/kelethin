// Constructors of engine classes.
#pragma implementation "viwndconnect.h"
#pragma implementation "viguibutton.h"
#include "viwndconnect.h"
#include "viguibutton.h"
#include "vilist.h"
#include "vicollide.h"
#include "vienvray.h"
#include "viparticlesystem.h"
#include "vifile.h"

extern "C" void *memset(void *, int, __SIZE_TYPE__);

VIParticleSystem::VIParticleSystem()
{
    particles = 0;
    particleCount = 0;
    raster = 0;
    time = 0;
}

// The same render states as the base class starts with, and no render state object or texture yet.
VIParticleDefinition::VIParticleDefinition()
{
    blendMode = BLEND_0;
    zWrite = false;
    zTest = true;
    textureConfiguration = TEXTURES1;
    texture = -1;
    raster = 0;
    material = -1;
}

VIGUIButton::VIGUIButton(char const *name, VIWndGenericRenderer *renderer, VIGUIDataStore *store)
    : VIGUIText(name, GUITYPE_BUTTON, renderer, store)
{
    nextPage = 0;
    action = 0;
}

VIGUIDataModel::VIGUIDataModel(char const *name, ModelType type)
{
    SetName(name);
    SetModelType(type);
}

VIFile::VIFile()
{
    handle = -1;
    mode = 0;
    atEnd = 0;
    position = 0;
    filePosition = 0;
    limit = 0;
    length = 0;
    memory = 0;
    pieceCount = 0;
    pieces = 0;
    piece = 0;
    offset = 0;
    reading = 0;
    BufferClear();
    bufferMemory = 0;
    buffer = 0;
}

VIEnvRay::VIEnvRay()
{
    first = 1;
    f30 = 0;
    flags = 0xF;
}

VICollBuffer::VICollBuffer()
{
    data = 0;
    Clear();
}

VIWndConnect::VIWndConnect()
{
    smap = -1;
    unknown78C = -1;
    an986 = -1;
    ppp = -1;
    pppoe = -1;
    spduart = -1;
    unknown7A0 = -1;
    child = 0;
    countdown = 0;
    restartRequired = 0;
    failing = 0;
}

VIWnd::VIWnd()
{
    parent = 0;
    app = 0;
    visible = 1;
}
