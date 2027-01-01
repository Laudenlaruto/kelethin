// What is loaded, by its number: VIResource is the part that all of it has, VIDictionary finds it.
#ifndef VIDICTIONARY_H
#define VIDICTIONARY_H

#include "vimap.h"

enum VIResourceType {
    VIRESOURCE_NONE,
    VIRESOURCE_SURFACE,
    VIRESOURCE_MATERIAL,
    VIRESOURCE_PALETTE,
    VIRESOURCE_SPRITE,
    VIRESOURCE_HSPRITE,
    VIRESOURCE_ANIMATION,
    VIRESOURCE_SKIN,
    VIRESOURCE_REFMAP,
    VIRESOURCE_CSPRITE,
    VIRESOURCE_COLLBUFFER,
    VIRESOURCE_PRIMBUFFER,
    VIRESOURCE_FONT,
    VIRESOURCE_13,
    VIRESOURCE_SOUND,
    VIRESOURCE_LODSPRITE,
    VIRESOURCE_POINTLIGHT,
    VIRESOURCE_SOUNDSPRITE,
    VIRESOURCE_PARTICLE,
    VIRESOURCE_PARTICLESPRITE,
    VIRESOURCE_GROUPSPRITE,
    VIRESOURCE_SPELLEFFECT,
    VIRESOURCE_STATICLIGHTING,
    VIRESOURCE_POINTSPRITE,
    VIRESOURCE_STREAMAUDIO,
    VIRESOURCE_FLORA,
    VIRESOURCE_EFFECTVOLUME
};

class VIResource {
public:
    VIResource() { users = 0; id = 0; }
    int AddUser() { return ++users; }
    int Release() { return --users; }

    unsigned int id;            // 0x000: in the dictionary, 0 for none
    int users;                  // 0x004
};

class VIDictionary {
public:
    struct VIDictEntry {
        VIResourceType type;    // 0x00
        int index;              // 0x04
    };

    VIDictionary();
    ~VIDictionary();
    int Init(int size);
    int Size();
    int Clear();
    int Add(VIResource &resource, unsigned int id, VIResourceType type, int index);
    int Find(unsigned int id, VIResourceType &type, int &index);
    int FindTyped(unsigned int id, VIResourceType type, int &index);
    int Remove(VIResource &resource);

    VIMap<unsigned int, VIDictEntry> map;   // 0x000
};

#endif
