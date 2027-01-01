// Placement new, as libstdc++'s <new> defines it; throw() keeps the compiler's null check, which retail has. The one definition of it for
// the engine. A file that also gets <new> (all that include service/*.h do) must include that first.
#ifndef PLACEMENTNEW_H
#define PLACEMENTNEW_H

#ifdef FAYDARK_PC
#include <new>
#elif !defined(__NEW__)         // the guard of <new>
inline void* operator new(__SIZE_TYPE__, void* p) throw() { return p; }
#endif

#endif
