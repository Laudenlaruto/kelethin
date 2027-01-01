// VIList<T>::Erase and Insert instances; retail inlined End() into them.
#define VILIST_INLINE_END
#include "../ptrint.h"
#include "vicontainers.h"

class VIFlatFile;
class VIGUIObject;
class VIPrimBuffer;
class VIGUIPage;
class VISurface;
struct VIXMLCallbackData;
typedef void (*VIXMLCallback)(VIXMLCallbackData);

template ptrint VIList<VIFlatFile *>::Erase(ptrint);
template ptrint VIList<VIGUIObject *>::Erase(ptrint);
template ptrint VIList<VIPrimBuffer *>::Erase(ptrint);
template ptrint VIList<VIGUIPage *>::Erase(ptrint);
template ptrint VIList<VISurface *>::Erase(ptrint);
template ptrint VIList<char *>::Erase(ptrint);
template ptrint VIList<VIGUIObject *>::Insert(VIGUIObject * const &, ptrint);
template ptrint VIList<VIGUIPage *>::Insert(VIGUIPage * const &, ptrint);
template ptrint VIList<VIXMLCallback>::Insert(VIXMLCallback const &, ptrint);
