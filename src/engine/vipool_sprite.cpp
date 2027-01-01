// The containers of VIHSprite: VIPool iterators, as retail inlined them into DestroyPool().
#define VIPOOL_INLINE_ITERATORS
#define VIPOOL_CALL_DESTROYPOOL
#include "vihsprite.h"

template int VIPool<VIHSpriteAttachment>::DestroyPool();
template int VIPool<VIHSpritePlay>::DestroyPool();
template int VIPool<VIHSpriteAttachment>::Allocate();     // after DestroyPool(), which it calls
