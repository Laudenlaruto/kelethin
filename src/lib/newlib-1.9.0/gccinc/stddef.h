/* Stand-in for GCC 2.96's own stddef.h (the toolchain does not ship it): the same __need_* protocol */
#if !defined(__need_size_t) && !defined(__need_wchar_t) && !defined(__need_NULL) && !defined(__need_ptrdiff_t) \
    && !defined(__need_wint_t)
#define _STDDEF_H
#define __need_size_t
#define __need_wchar_t
#define __need_NULL
#define __need_ptrdiff_t
#endif
#if defined(__need_size_t) && !defined(__size_t_defined)
#define __size_t_defined
typedef __SIZE_TYPE__ size_t;
#endif
#if defined(__need_ptrdiff_t) && !defined(__ptrdiff_t_defined)
#define __ptrdiff_t_defined
typedef __PTRDIFF_TYPE__ ptrdiff_t;
#endif
#if defined(__need_wchar_t) && !defined(__wchar_t_defined)
#define __wchar_t_defined
#ifndef __cplusplus
typedef __WCHAR_TYPE__ wchar_t;
#endif
#endif
#if defined(__need_wint_t) && !defined(__wint_t_defined)
#define __wint_t_defined
typedef unsigned int wint_t;
#endif
#if defined(__need_NULL)
#undef NULL
#ifdef __GNUG__
#define NULL __null
#else
#define NULL ((void *)0)
#endif
#endif
#ifdef _STDDEF_H
#define offsetof(type, member) ((size_t) &((type *)0)->member)
#endif
#undef __need_size_t
#undef __need_wchar_t
#undef __need_NULL
#undef __need_ptrdiff_t
#undef __need_wint_t
