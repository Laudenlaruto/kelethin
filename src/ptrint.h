// Addresses that the game keeps in numbers, for machines with 8-byte pointers. On the PS2 all of this is what the original has: int, a pointer, <? and >?.
#ifndef PTRINT_H
#define PTRINT_H

#ifndef FAYDARK_PC

typedef int ptrint;                         // a number that can hold an address
typedef unsigned int uptrint;

#define FILE_POINTER(T) T *                 // a pointer in a structure that is read from a file, or written to one
#define FILE_RELOCATE(p, base) ((p) += (int)(base))
#define FILE_OFFSET(p) ((int)(p))           // what it holds before that

// An inline function that other files call: the old compiler kept a copy in the file that has "#pragma implementation".
#define KEPT

// A place of the hardware: a device's register, the scratchpad, the memory of a vector unit. And an address as the DMA wants it.
#define DEVICE(address) (address)

// Fires and torches flicker by a number that is made of their own address.
#define ADDRESS_SEED(p) (int)p
#define DMA_ADDRESS(p) (ptrint)p

// The address of a text as an argument of usprintf, where all of them are floats
#define TEXT_ARGUMENT(p) (ptrint)p

#define VA_LIST_PASSED(p) p                 // a va_list for a parameter that is a pointer

#define LESSER(a, b) ((a) <? (b))
#define GREATER(a, b) ((a) >? (b))
#define TO_LESSER(a, b) ((a) <?= (b))       // a = LESSER(a, b)
#define TO_GREATER(a, b) ((a) >?= (b))

#else

typedef __INTPTR_TYPE__ ptrint;
typedef __UINTPTR_TYPE__ uptrint;

// Four bytes, as in the file: the distance from the start of the game's memory, which is one block of less than 4 GB (0: no pointer).
extern char *gameMemory;
template <class T> struct FilePointer {
    unsigned int at;
    operator T *() const { return at ? (T *)(gameMemory + at) : 0; }
    T *operator->() const { return *this; }
    FilePointer &operator=(T *p) { at = p ? (unsigned int)((char *)p - gameMemory) : 0; return *this; }
};
#define FILE_POINTER(T) FilePointer<T>
template <class T> inline void FILE_RELOCATE(FilePointer<T> &p, const void *base) { p.at += (unsigned int)((const char *)base - gameMemory); }
template <class T> inline int FILE_OFFSET(const FilePointer<T> &p) { return p.at; }

#define KEPT __attribute__((used))

// Memory of the game's instead of the hardware (port/platform/device.cpp); what is written there is for the renderer. The DMA's addresses are distances like FilePointer's.
ptrint devicePlace(unsigned int address);
#define DEVICE(address) devicePlace(address)
int addressSeed(const void *p);
#define ADDRESS_SEED(p) addressSeed(p)
#define DMA_ADDRESS(p) (long)(unsigned int)((char *)(p) - gameMemory)

// usprintf takes its arguments as floats, the addresses of texts, too. A float holds no address here, so it gets a number that stands for one, and usprintf asks for the address
// (port/platform/device.cpp). The number is good for the next 4095 texts.
int textArgument(const void *text);
const void *textOfArgument(float number);
#define TEXT_ARGUMENT(p) textArgument(p)

// The arguments of a function with `...`, handed on as an address
#if defined(__x86_64__) && !defined(_WIN32)
#define VA_LIST_OF(p) (*(va_list *)(p))
#define VA_LIST_PASSED(p) p
#elif defined(__aarch64__) && !defined(__APPLE__)       // a structure
#define VA_LIST_OF(p) (*(va_list *)(p))
#define VA_LIST_PASSED(p) &(p)
#else
#define VA_LIST_OF(p) (*(va_list *)&(p))
#define VA_LIST_PASSED(p) p
#endif

#define LESSER(a, b) __extension__({ __typeof__((a) + (b)) x_ = (a), y_ = (b); x_ < y_ ? x_ : y_; })
#define GREATER(a, b) __extension__({ __typeof__((a) + (b)) x_ = (a), y_ = (b); x_ > y_ ? x_ : y_; })
template <class A, class B> inline A &TO_LESSER(A &a, B b) { if (b < a) a = b; return a; }
template <class A, class B> inline A &TO_GREATER(A &a, B b) { if (b > a) a = b; return a; }

#endif

#endif
