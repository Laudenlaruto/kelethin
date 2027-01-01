// What typeid gives: the compiler's <typeinfo>, as far as the game uses it.
#ifndef TYPEINFO_H
#define TYPEINFO_H

#ifdef FAYDARK_PC
#include <typeinfo>
using std::type_info;
#else
class type_info {
public:
    const char *name;                                   // 0x00: the vptr sits behind it in this ABI
    virtual ~type_info();
    bool operator==(const type_info &) const;
    bool operator!=(const type_info &other) const { return !(*this == other); }
};
#endif

#endif
