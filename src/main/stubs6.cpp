// libstdc++/libc one-liners and template instantiations.
template <class T>
void swap(T &a, T &b)
{
    T t = a;
    a = b;
    b = t;
}

template void swap(int &, int &);
template void swap(short &, short &);
template void swap(float &, float &);

