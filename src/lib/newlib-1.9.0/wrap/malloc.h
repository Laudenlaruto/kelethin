/* The game links with --wrap=malloc,calloc,free,realloc, so its objects call the __wrap_ versions. The C names
   stay; only the symbol the call is assembled to changes (as src/lib/zlib/sys/stdlib.h). Given with -include to
   the newlib files that call them (config/cflags.txt). */
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
void *malloc(size_t) __asm__("__wrap_malloc");
void *calloc(size_t, size_t) __asm__("__wrap_calloc");
void free(void *) __asm__("__wrap_free");
void *realloc(void *, size_t) __asm__("__wrap_realloc");
#ifdef __cplusplus
}
#endif
