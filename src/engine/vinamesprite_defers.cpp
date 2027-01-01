// VINameSprite: the names that are drawn after everything else. Their constructors run before main().
#define VIMATRIX44_CTOR
#define VIRECT_CTOR
#include "visprite.h"

int VINameSprite::NumNameDefers = 0;
VINameSprite::NameDefer VINameSprite::NameDefers[24];
