// Where a member stands in its class, as a constant: for the few views that begin next to an object and not at it.
#ifndef FIELDOFFSET_H
#define FIELDOFFSET_H

#if defined(__GNUC__) && __GNUC__ < 3        // the game's compiler has no __builtin_offsetof
#define FIELD_OFFSET(type, member) ((unsigned int)&((type *)0)->member)
#else
#define FIELD_OFFSET(type, member) __builtin_offsetof(type, member)
#endif

#endif
