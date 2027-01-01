// VICSprite destructor.
#include "vicsprite.h"

class VICSpritePartEmitter;

extern "C" {
unsigned int VIHashRefID(const char *name);
unsigned int VIHashResourceID(const char *name);
}

class VISpriteLayout {
public:
    char pad0[0x3C];
};

const unsigned int VICSprite::PrimSoundRefID = VIHashRefID("Primary Sound");
const unsigned int VICSprite::PrimSoundBPURefID = VIHashRefID("Primary Sound_BPU");
const unsigned int VICSprite::PrimSoundBPLRefID = VIHashRefID("Primary Sound_BPL");
const unsigned int VICSprite::SecSoundRefID = VIHashRefID("Secondary Sound");
const unsigned int VICSprite::SecSoundBPURefID = VIHashRefID("Secondary Sound_BPU");
const unsigned int VICSprite::SecSoundBPLRefID = VIHashRefID("Secondary Sound_BPL");
const unsigned int VICSprite::Particle1RefID = VIHashRefID("Particle 1");
const unsigned int VICSprite::Particle1BPURefID = VIHashRefID("Particle 1_BPU");
const unsigned int VICSprite::Particle1BPLRefID = VIHashRefID("Particle 1_BPL");
const unsigned int VICSprite::Particle2RefID = VIHashRefID("Particle 2");
const unsigned int VICSprite::Particle2BPURefID = VIHashRefID("Particle 2_BPU");
const unsigned int VICSprite::Particle2BPLRefID = VIHashRefID("Particle 2_BPL");
unsigned int VICSprite::FontResourceID = VIHashResourceID("Arial");
VIColor32 VICSprite::NameColors[3] = { VIColor32(212, 192, 111, 255), VIColor32(100, 175, 220, 255), VIColor32(90, 255, 80, 255) };

VICSprite::~VICSprite()
{
    Clear();
}
