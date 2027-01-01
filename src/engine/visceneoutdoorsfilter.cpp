// Container template instantiations of this unit.
#include "../ptrint.h"
#include "vicontainers.h"
#include "vimath.h"
#include "vielements.h"

class VIHSpriteAnim;
class VIRefMap;
class VISprite;
class VIStaticLighting;

template VIList<VIActor>::VIList();
template VIPool<VISprite *>::VIPool();
template VIPool<VIHSpriteAnim *>::VIPool();
template VIPool<VIRefMap *>::VIPool();
template VIPool<VIStaticLighting *>::VIPool();
template VIArray<VIClipEntry>::VIArray();
template VIArray<VIPlane>::VIArray();
template VIList<VIActor>::~VIList();
template VIPool<VISprite *>::~VIPool();
template VIPool<VIHSpriteAnim *>::~VIPool();
template VIPool<VIRefMap *>::~VIPool();
template VIPool<VIStaticLighting *>::~VIPool();
template VIArray<VIClipEntry>::~VIArray();
template VIArray<VIPlane>::~VIArray();
template int VIPool<VISprite *>::Init(int);
template int VIPool<VIHSpriteAnim *>::Init(int);
template int VIPool<VIRefMap *>::Init(int);
template int VIPool<VIStaticLighting *>::Init(int);
template int VIPool<VISprite *>::Clear();
template int VIPool<VIStaticLighting *>::Clear();
template int VIPool<VIRefMap *>::Clear();
template int VIPool<VIHSpriteAnim *>::Clear();
template int VIPool<VIHSpriteAnim *>::Allocate();
template int VIPool<VIStaticLighting *>::Allocate();
template int VIPool<VIRefMap *>::Allocate();
template int VIPool<VIHSpriteAnim *>::DestroyPool();
template int VIPool<VIRefMap *>::DestroyPool();
template int VIPool<VIStaticLighting *>::DestroyPool();
template int VIPool<VISprite *>::Begin() const;
template int VIPool<VIStaticLighting *>::Begin() const;
template int VIPool<VIRefMap *>::Begin() const;
template int VIPool<VIHSpriteAnim *>::Begin() const;
template int VIPool<VISprite *>::End() const;
template int VIPool<VIStaticLighting *>::End() const;
template int VIPool<VIRefMap *>::End() const;
template int VIPool<VIHSpriteAnim *>::End() const;
template ptrint VIList<VIActor>::End() const;
template int VIPool<VISprite *>::Size() const;
template int VIList<VIActor>::Size() const;
template int VIPool<VIHSpriteAnim *>::Size() const;
template int VIPool<VIStaticLighting *>::Size() const;
