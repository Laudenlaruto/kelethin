#include "vielements.h"
#include "vicontainers.h"

template VIVector<int>::VIVector();
template VIVector<int>::~VIVector();
template int VIVector<int>::Init(int);
template int VIVector<int>::Clear();
template int VIVector<int>::Allocate();
template int VIVector<int>::Add(const int &);
template int VIVector<int>::DestroyPool();
template VIVector<VIHSpriteNode>::VIVector();
template VIVector<VIHSpriteNode>::~VIVector();
template int VIVector<VIHSpriteNode>::Init(int);
template int VIVector<VIHSpriteNode>::Clear();
template int VIVector<VIHSpriteNode>::Allocate();
template int VIVector<VIHSpriteNode>::Add();
template int VIVector<VIHSpriteNode>::DestroyPool();
template VIVector<VIMatrix44>::VIVector();
template VIVector<VIMatrix44>::~VIVector();
template int VIVector<VIMatrix44>::Init(int);
template int VIVector<VIMatrix44>::Clear();
template int VIVector<VIMatrix44>::Allocate();
template int VIVector<VIMatrix44>::Add();
template int VIVector<VIMatrix44>::DestroyPool();
template VIVector<VISceneDisplayElem>::VIVector();
template VIVector<VISceneDisplayElem>::~VIVector();
template int VIVector<VISceneDisplayElem>::Init(int);
template int VIVector<VISceneDisplayElem>::Clear();
template int VIVector<VISceneDisplayElem>::Allocate();
template int VIVector<VISceneDisplayElem>::Add(const VISceneDisplayElem &);
template int VIVector<VISceneDisplayElem>::DestroyPool();
