// Container template members whose code does not depend on the element's layout; the element types
// are placeholders.
#include "../ptrint.h"
#include "vicontainers.h"
#include "vimath.h"
#include "vielements.h"

class VIFlatFile;
class VIGUIObject;
class VIGUIPage;
class VIPrimBuffer;
class VISurface;

template int VIArray<VIZoneRoom>::Init(int);
template int VIList<VIFlatFile *>::Clear();
template int VIList<VIGUIObject *>::Clear();
template int VIList<VIPrimBuffer *>::Clear();
template int VIList<VIGUIPage *>::Clear();
template int VIList<VISurface *>::Clear();
template int VIArray<VIZoneLeaf>::Clear();
template int VIArray<VIZoneNode>::Clear();
template int VIArray<VIZoneRoom>::Clear();
template int VIArray<VIClipEntry>::Clear();
template int VIArray<VIWorldLeaf>::Clear();
template int VIArray<VIWorldNode>::Clear();
template int VIArray<VIWorldRegion>::Clear();
template int VIArray<VIHSpriteTrigger>::Clear();
template int VIArray<VIRadialFloraSet>::Clear();
template int VIArray<VIRadialFloraDist>::Clear();
template int VIArray<VIRadialFloraInst>::Clear();
template int VIArray<VIRadialFloraModel>::Clear();
template int VIArray<VICSpritePartEmitter>::Clear();
template int VIArray<VIZone>::Clear();
template int VIArray<VIPlane>::Clear();
template int VIArray<VIVect3>::Clear();
template ptrint VIList<VIActor>::Begin() const;
template ptrint VIList<VIFlatFile *>::Begin() const;
template ptrint VIList<VIGUIObject *>::Begin() const;
template ptrint VIList<VIPrimBuffer *>::Begin() const;
template ptrint VIList<VIGUIPage *>::Begin() const;
template ptrint VIList<VISurface *>::Begin() const;
template int VIPool<VIHSpritePlay>::Begin() const;
template int VIPool<VILoaderTrans>::Begin() const;
template int VIPool<VIHSpriteAttachment>::Begin() const;
