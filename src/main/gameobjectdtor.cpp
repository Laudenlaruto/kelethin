// GameObject's destructor (main/GameObject), on its own.
#include "gameobject.h"
#include "objectlists.h"

void objectRemoveString(char *s, GameObject *o);

// The `index`th name of an object among its tags ("name=..."), 0 for none (as findTagString).
inline char *nameTag(GameObject *o, int index)
{
    if (!o->tags)
        return 0;
    for (char *p = "name"; *p; p++) {
        int c = *p;
        int d = c;
        if (isupper(c))
            d = c + 32;
        *p = d;
    }
    for (int i = 0; o->tags[i]; i++) {
        if (strncmp(o->tags[i], "name", strlen("name")) == 0) {
            char *v = o->tags[i] + strlen("name");
            if (*v == '=' && index-- == 0)
                return v + 1;
        }
    }
    return 0;
}

// Forgets the names of the object; its lists are given back on their own.
GameObject::~GameObject()
{
    for (int i = 0;; i++) {
        if (!nameTag(this, i))
            break;
        objectRemoveString(nameTag(this, i), this);
    }
}
