#include <stddef.h>
#ifdef _WIN32
#define IMPORT __declspec(dllimport)
#else
#define IMPORT
#endif
IMPORT void *_aligned_malloc(size_t, size_t);
IMPORT void _aligned_free(void *);
void *__mingw_aligned_malloc(size_t size, size_t alignment) {
    return _aligned_malloc(size, alignment);
}
void __mingw_aligned_free(void *ptr) { _aligned_free(ptr); }
