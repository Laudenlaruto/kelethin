// What GCC 2.96's own <stdarg.h> says (the toolchain here ships without its headers). va_start takes the list by reference,
// so the list lives in memory: retail stores it on the stack before it passes it on.
#ifndef STDARG_H
#define STDARG_H

typedef __builtin_va_list va_list;
#define va_start(ap, last) __builtin_stdarg_start(ap, last)
#define va_arg(ap, type) __builtin_va_arg(ap, type)
#define va_end(ap) __builtin_va_end(ap)

#endif
