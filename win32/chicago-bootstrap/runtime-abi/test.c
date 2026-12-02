#include <stddef.h>
#include <assert.h>
void *__mingw_aligned_malloc(size_t, size_t);
void __mingw_aligned_free(void *);
static int object, freed;
void *_aligned_malloc(size_t n, size_t a) { assert(n == 123 && a == 64); return &object; }
void _aligned_free(void *p) { assert(p == &object); freed++; }
int main(void) { void *p = __mingw_aligned_malloc(123, 64); assert(p == &object); __mingw_aligned_free(p); assert(freed == 1); return 0; }
