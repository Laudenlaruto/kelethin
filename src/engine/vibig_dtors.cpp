// Destructors of the large engine objects: scene, setup, renderer and interface.
// PC64: with 8-byte pointers its socket and its strings stand elsewhere than here.
// VIRealmInterface is partial: the real one is in service/virealminterface.h, whose files get the C++ library.

#pragma implementation "viguipage.h"
#include "visetup.h"
#include "viguipage.h"
#include "vihsprite.h"
#include "text.h"
#include "viudpsocket.h"

extern "C" void free(void *);
extern "C" int printf(const char *, ...);

VIScene::~VIScene()
{
    Clear();
}

VISetup::~VISetup() {}

class Encryptor {
public:
    String key;                                 // 0x0
    String text;                                // 0x4
    String result;                              // 0x8

    virtual void Dummy();
    virtual ~Encryptor();
};

Encryptor::~Encryptor() {}

namespace RealmService {

class RealmGatewayAPI {
public:
    char pad0[8];

    virtual void Dummy();
    virtual ~RealmGatewayAPI();
};

}

class VIRealmInterface : public RealmService::RealmGatewayAPI {
public:
    virtual ~VIRealmInterface();

    char padC[0xD44 - 0xC];
    VIUDPSocket socket;                         // 0xD44
    char padD8C[0x10BC - 0xD8C];
    String names[100];                          // 0x10BC
    String values[100];                         // 0x124C
};

VIRealmInterface::~VIRealmInterface() {}

inline VIGUISelectionGrid::~VIGUISelectionGrid()
{
    if (cells) {
        for (int i = 0; i < width; i++) {
            if (cells[i]) {
                delete[] cells[i];
                cells[i] = 0;
            }
        }
        delete[] cells;
    }
    height = -1;
    width = -1;
    column = 0;
    row = 0;
    cells = 0;
}

// Retail keeps this in s3 and the list address in s4 (swapped here).
// Not exact, and not listed: it stands here because the description of the type (__tf...) comes with it, and that is exact.
VIGUIPage::~VIGUIPage()
{
    printf("Page destructor for %s\n", this);
    for (ptrint it = objects.Begin(); it != objects.End();) {
        VIGUIObject *object = *(VIGUIObject **)it;
        it = objects.Erase(it);
        delete object;
    }
    if (selector) {
        delete selector;
        selector = 0;
    }
    InternalInit();
}
