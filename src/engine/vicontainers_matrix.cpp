// The instances of the containers that make matrices: retail has the constructor of VIMatrix44 expanded in them.
#define VIMATRIX44_CTOR
#include "vihsprite.h"
#include "viradialflora.h"

template int VIVector<VIMatrix44>::Add();
template int VIVector<VIHSpriteNode>::Add();
template int VIArray<VIRadialFloraInst>::Allocate();
