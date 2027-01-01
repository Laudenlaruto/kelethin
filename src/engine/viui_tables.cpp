// srs/VIUI: the tables of its sounds and textures, and loading what it needs.
#include "viui.h"
#include "visounddevice.h"

class VIRaster;

extern "C" unsigned int VIHashResourceID(const char *name);

extern VIUISound UISounds[17];
extern VIUITexture UITextures[251];

VIUISound *GetUISound(VIUISoundId id)
{
    if ((unsigned int)id >= 17)
        return &UISounds[0];
    return &UISounds[id];
}

VIUITexture *GetUITexture(VIUITexId id)
{
    if ((unsigned int)id >= 251)
        return &UITextures[0];
    return &UITextures[id];
}

int VIUI::Init(VIRaster *raster, VISoundDevice *sound, VIDictionary *dictionary)
{
    this->raster = raster;
    soundDevice = sound;
    this->dictionary = dictionary;
    int result;
    if (ReloadWords() < 0) {
        result = -1;
    } else {
        result = textures.Load("data\\textures.txt");
        if (result == 0) {
            result = sounds.Load("data\\UISound.txt");
            if (result == 0)
                language = 0;
        }
    }
    return result;
}

int VIUI::SoundPlay(const char *name, float volume)
{
    VIResourceType type;
    int index;
    if (dictionary->Find(VIHashResourceID(name), type, index)) {
        int handle = soundDevice->Play(index, 127, VISOUNDCLASS_EFFECT);
        if (handle >= 0)
            soundDevice->SetVolume(handle, volume);
    }
    return 0;
}
