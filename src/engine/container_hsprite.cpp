// The containers of VIHSprite, with the layout of what is in them.
#define VIVECT3_COPY
#define VIQUAT_COPY
#define VIMATRIX44_CTOR
#define VIMATRIX44_COPY
#define VIPOOL_CALL_DESTROYPOOL

// In the order that expands in each what retail has expanded there.
#include "vihsprite.h"
template int VIPool<VIHSpritePlayNode>::Add();
template int VIPool<VIHSpriteAttachment>::Erase(int);
template int VIPool<VIHSpriteAttachment>::Allocate();
template int VIPool<VIHSpritePlay>::Allocate();
template int VIPool<VIHSpritePlayNode>::Next(int) const;
template int VIPool<VIHSpritePlayNode>::Clear();
template int VIPool<VIHSpritePlayNode>::Init(const VIPool<VIHSpritePlayNode> &);
template int VIPool<VIHSpritePlayNode>::DestroyPool();
template int VIPool<VIHSpritePlayNode>::Allocate();
template int VIPool<VIHSpritePlayNode>::LinkFreeChain(int);
template int VIPool<VIHSpritePlayNode>::End() const;
template int VIPool<VIHSpritePlayNode>::Begin() const;
template int VIArray<VIHSpriteTrigger>::Clear();
template int VIArray<VIHSpriteTrigger>::Init(const VIArray<VIHSpriteTrigger> &);
template int VIVector<VIMatrix44>::Clear();
template int VIVector<VIMatrix44>::Init(const VIVector<VIMatrix44> &);
template int VIVector<VIHSpriteNode>::Clear();
template int VIVector<VIHSpriteNode>::Init(const VIVector<VIHSpriteNode> &);
template int VIVector<VIMatrix44>::DestroyPool();
template int VIVector<VIMatrix44>::Allocate();
template int VIVector<VIHSpriteNode>::Allocate();
template int VIPool<VIHSpriteAttachment>::End() const;
template int VIPool<VIHSpriteAttachment>::Begin() const;
template int VIPool<VIHSpriteAttachment>::Next(int) const;
template int VIPool<VIHSpriteAttachment>::Clear();
template int VIPool<VIHSpriteAttachment>::Init(const VIPool<VIHSpriteAttachment> &);
template int VIPool<VIHSpritePlay>::End() const;
template int VIPool<VIHSpritePlay>::Begin() const;
template int VIPool<VIHSpritePlay>::Next(int) const;
template int VIPool<VIHSpritePlay>::Clear();
template int VIPool<VIHSpritePlay>::Init(const VIPool<VIHSpritePlay> &);
