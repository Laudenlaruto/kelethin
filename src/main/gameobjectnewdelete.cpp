// GameObject's operator delete (main/GameObject_2), apart from the headers.
#define GAMEOBJECT_MEMORY
#include "gameobjectbase.h"
void GameObject::operator delete(void *p)
{
    blockFree(p);
}
