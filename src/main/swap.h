// std::swap-style helper (instantiated per type in the units that use it).
#ifndef SWAP_H
#define SWAP_H

template <class T>
void swap(T &a, T &b)
{
    T tmp = a;
    a = b;
    b = tmp;
}

#endif
