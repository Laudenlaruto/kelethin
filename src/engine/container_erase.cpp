// The members of VIPool, VIMap, VIMultiMap and VISet that link and unlink nodes: exact with the union members of
// VIPool::Slot and the trees' Node (vicontainers.h, vimap.h), none of them without.
#define VIPOOL_INLINE_END
// These are of units in which retail inlined End().
#include "viloader.h"
#include "vieesurfcache.h"
class VIParticleMotif;
class VIPrimBuffer;
class VIColorBuffer;
class VISurface;
class VIMaterialPal;
class VISprite;
class VIHSpriteAnim;
class VIRefMap;
class VIStaticLighting;

template int VIPool<VIParticleMotif *>::Erase(int);
template int VIPool<VIPrimBuffer *>::Erase(int);
template int VIPool<VIColorBuffer *>::Erase(int);
template int VIPool<VISurface *>::Erase(int);
template int VIPool<VIMaterialPal *>::Erase(int);
template int VIPool<VISprite *>::Erase(int);
template int VIPool<VIHSpriteAnim *>::Erase(int);
template int VIPool<VIRefMap *>::Erase(int);
template int VIPool<VIStaticLighting *>::Erase(int);
template int VIPool<VIHSpriteAttachment>::Allocate();
template int VIPool<VIHSpriteAttachment>::LinkFreeChain(int);
template int VIPool<VIHSpriteAttachment>::Add(const VIHSpriteAttachment &);
template int VIPool<VIHSpriteAttachment>::Erase(int);
template int VIPool<VIEEBucket>::Allocate();
template int VIPool<VIEEBucket>::LinkFreeChain(int);
template int VIPool<VIEEBucket>::Add(const VIEEBucket &);
template int VIPool<VIEEBucket>::Erase(int);
template int VIPool<VIRasterMaterialLRU>::Allocate();
template int VIPool<VIRasterMaterialLRU>::LinkFreeChain(int);
template int VIPool<VIRasterMaterialLRU>::Add(const VIRasterMaterialLRU &);
template int VIPool<VIRasterMaterialLRU>::Erase(int);
template int VIPool<VILoaderTrans>::Allocate();
template int VIPool<VILoaderTrans>::LinkFreeChain(int);
template int VIPool<VILoaderTrans>::Add(const VILoaderTrans &);
template int VIPool<VILoaderTrans>::Erase(int);
template int VIPool<VIEEBucket>::Insert(const VIEEBucket &, int);
template int VIPool<VIRasterMaterialLRU>::MoveToLast(int);
template int VIPool<VIHSpritePlay>::LinkFreeChain(int);
template int VIPool<VIHSpritePlay>::Add();
template int VIPool<VIHSpritePlay>::Erase(int);
