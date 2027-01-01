// Unit main/ParticleMorphEffect.
// swap<int>(int &, int &) (0x003131A0) is a linkonce template instantiation: tools/match.py and the linker
// config cannot place those yet (match.py reports 0 functions), so it is not verified or listed in
// config/decompiled.txt. The template is in swap.h.
#include "swap.h"

template void swap<int>(int &, int &);
