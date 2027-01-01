// Small accessors of srs/VIGameOptions.
#include "vigameoptions.h"
#include "vistring.h"

extern "C" void *memset(void *, int, __SIZE_TYPE__);

extern "C" char *strncpy(char *, const char *, __SIZE_TYPE__);

int VIMemCardWriteFile(const char *name, const void *data, int size);

static VIGameOptions sGameOptions;

VIGameOptions *VIGetGameOptions()
{
    return &sGameOptions;
}

const char *VIGameOptions::Username() const
{
    return &username[0];
}

const char *VIGameOptions::Password() const
{
    return &password[0];
}

const unsigned short *VIGameOptions::HomeShardName() const
{
    return &homeShardName[0];
}

void VIGameOptions::SetUsername(const char *a0)
{
    strncpy(&username[0], a0, 0x3F);
    ((char *)this)[0x4F] = 0;
}

void VIGameOptions::SetPassword(const char *a0)
{
    strncpy(&password[0], a0, 0x3F);
    ((char *)this)[0x8F] = 0;
}

void VIGameOptions::SetHomeShardName(const unsigned short *a0)
{
    VIString::strcpy16((unsigned short *)&homeShardName[0], 0x40, a0);
}

VIGameOptions::VIGameOptions()
{
    SetDefaults();
}

void VIGameOptions::SetDefaults()
{
    memset(this, 0, 0x400);
    version = 0;
    music = 0;
    output = 1;
    musicVolume = 1.0f;
    cameraType = 0;
    cameraAxis = 0;
    effectVolume = 1.0f;
    unknown97 = 1;
    magic = 0x1234567;
}

int VIGameOptions::Save()
{
    return VIMemCardWriteFile("game.opt", this, 0x400);
}
