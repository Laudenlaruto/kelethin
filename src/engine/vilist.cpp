// VIList<T> instances.
#include "../ptrint.h"
#include "vicontainers.h"

class VIFlatFile;
class VIGUIObject;
class VIPrimBuffer;
class VIGUIPage;
class VISurface;
struct VIXMLCallbackData;
typedef void (*VIXMLCallback)(VIXMLCallbackData);

template int VIList<VIPrimBuffer *>::Init();
template int VIList<VISurface *>::Init();
template int VIList<VIFlatFile *>::Clear();
template int VIList<VIGUIObject *>::Clear();
template int VIList<VIPrimBuffer *>::Clear();
template int VIList<VIGUIPage *>::Clear();
template int VIList<VISurface *>::Clear();
template int VIList<VIXMLCallback>::Clear();
template int VIList<char *>::Clear();
template ptrint VIList<VIFlatFile *>::Add(VIFlatFile * const &);
template ptrint VIList<VIGUIObject *>::Add(VIGUIObject * const &);
template ptrint VIList<VIPrimBuffer *>::Add(VIPrimBuffer * const &);
template ptrint VIList<VIGUIPage *>::Add(VIGUIPage * const &);
template ptrint VIList<VISurface *>::Add(VISurface * const &);
template ptrint VIList<VIXMLCallback>::Add(VIXMLCallback const &);
template ptrint VIList<char *>::Add(char * const &);
template ptrint VIList<VIXMLCallback>::Erase(ptrint);
