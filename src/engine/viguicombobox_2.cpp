// Small accessors of srs/VIGUIComboBox_2.
#pragma implementation "viguicombobox.h"
#include "../ptrint.h"
#include "viguicombobox.h"

template ptrint VIList<char *>::End() const;
template int VIList<char *>::Size() const;
template ptrint VIList<char *>::Next(ptrint) const;
template VIList<char *>::VIList();

template VIList<char *>::~VIList();
