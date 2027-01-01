// Destructors of containers of owned objects, sprites, zones and sockets.

#pragma implementation "viguimodels.h"
#include "vispelleffect.h"
#include "tcpmanager.h"
#include "viudpsocket.h"
#include "vinetworkstatus.h"
#include "viguidatamodel.h"
#include "viguimodels.h"

extern "C" void free(void *);
extern "C" int printf(const char *, ...);
extern "C" void *memset(void *, int, __SIZE_TYPE__);
extern "C" int sceLibnetTerminate(void *);
extern "C" int close(int);

VIHSprite::~VIHSprite()
{
    Clear();
}

VIZone::~VIZone() {}

VISpellActiveEvent::~VISpellActiveEvent()
{
    if (actor != -1)
        scene->ReleaseActor(actor);
    if (secondActor != -1)
        scene->ReleaseActor(secondActor);
    delete emitter;
    delete secondEmitter;
    delete blender;
}

VIUDPSocket::~VIUDPSocket()
{
    Close();
    if (context) {
        free(context);
        context = 0;
        sceLibnetTerminate(client);
    }
    port = -1;
    id = -1;
}

VINetworkStatus::~VINetworkStatus()
{
    if (buffer) {
        free(buffer);
        buffer = 0;
        printf("a1\n");
        sceLibnetTerminate(this);
        printf("a2\n");
    }
    memset(this, 0, 0x3C);
    memset(interfaces, 0, sizeof(interfaces));
    interfaceCount = 0;
}

VIGUIStringDataModel::~VIGUIStringDataModel()
{
    if (text)
        free(text);
    limit = -1;
}

BlockAllocator::~BlockAllocator()
{
    while (head) {
        data_block *node = head;
        head = node->next;
        if (node->data)
            delete[] node->data;
        delete node;
        count--;
    }
}
