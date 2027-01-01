// Container instantiations of srs/tf18VIGUISelectionGrid.
#include "../ptrint.h"
#include "vicontainers.h"

class VIGUIObject;

template ptrint VIList<VIGUIObject *>::End() const;
template int VIList<VIGUIObject *>::Size() const;
template ptrint VIList<VIGUIObject *>::Next(ptrint) const;
template VIList<VIGUIObject *>::VIList();


template VIList<VIGUIObject *>::~VIList();
