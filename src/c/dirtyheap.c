/* Test builds only (DIRTY=1 ./build.sh windows): every allocation arrives full of rubbish, as it may on a real machine. Linked with --wrap. */
#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#ifdef _WIN32
#include <malloc.h>
#define SIZE _msize
#else
#include <malloc.h>
#define SIZE malloc_usable_size
#endif
void *__real_malloc(size_t); void *__real_realloc(void *, size_t);
void *__wrap_malloc(size_t n) { void *p = __real_malloc(n); if (p) memset(p, 0xCD, n); return p; }
void *__wrap_realloc(void *q, size_t n) { size_t old = q ? SIZE(q) : 0; void *p = __real_realloc(q, n); if (p && n > old) memset((char *)p + old, 0xCD, n - old); return p; }
