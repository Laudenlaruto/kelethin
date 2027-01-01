// Container instantiations of srs/tf10VIFlatFile.
#include "../ptrint.h"
#include "vicontainers.h"

class VIFlatFile;

template VIList<VIFlatFile *>::VIList();
template ptrint VIList<VIFlatFile *>::End() const;
template ptrint VIList<VIFlatFile *>::Next(ptrint) const;


template VIList<VIFlatFile *>::~VIList();
