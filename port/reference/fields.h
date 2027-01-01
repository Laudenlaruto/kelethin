// Whole objects of both sides compared, member by member (build/port/layout.txt, made by layout.py).
#pragma once
#include "original.h"
#include <functional>

struct Fields {
    bool load(const char *file);
    // Tells every member that differs: its name and the two values. An address is the same when both are 0 or neither is.
    // `type` is the class as typeid names it ("6Goblin"). false: the class is not in the list.
    bool compare(const std::string &type, const void *here, EE &ee, uint32_t there, const std::function<void(const std::string &)> &tell) const;
    long compared() const { return count; }

private:
    struct Member { int ps2, here, size; char kind; std::string name; };
    std::map<std::string, std::vector<Member>> classes;
    mutable long count = 0;
};
