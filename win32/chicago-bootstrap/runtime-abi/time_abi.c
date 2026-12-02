#include <stdint.h>
#include <limits.h>
#include <errno.h>
#include <time.h>

int chicago_gmtime64(struct tm *, const int64_t *);
#ifdef CHICAGO_TIME_HOST
extern int chicago_legacy_localtime(struct tm *, int32_t);
extern int32_t chicago_legacy_mktime(struct tm *);
extern void chicago_filetime(uint32_t *, uint32_t *);
#else
#include <windows.h>
/* The legacy CRT returns one shared tm. Serialize our use of both entrypoints. */
__declspec(dllimport) struct tm *legacy_localtime(const int32_t *) __asm__("localtime");
__declspec(dllimport) int32_t legacy_mktime(struct tm *) __asm__("mktime");
static int chicago_legacy_localtime(struct tm *out, int32_t t) {
    HANDLE lock = CreateMutexA(0, FALSE, "ChicagoRubyTime64CRTLock");
    if (!lock) return EINVAL;
    DWORD wait = WaitForSingleObject(lock, INFINITE);
    if (wait != WAIT_OBJECT_0 && wait != WAIT_ABANDONED) { CloseHandle(lock); return EINVAL; }
    struct tm *p = legacy_localtime(&t);
    if (p) *out = *p;
    ReleaseMutex(lock); CloseHandle(lock);
    return p ? 0 : ERANGE;
}
static int32_t chicago_legacy_mktime(struct tm *t) {
    HANDLE lock = CreateMutexA(0, FALSE, "ChicagoRubyTime64CRTLock");
    if (!lock) return -1;
    DWORD wait = WaitForSingleObject(lock, INFINITE);
    if (wait != WAIT_OBJECT_0 && wait != WAIT_ABANDONED) { CloseHandle(lock); return -1; }
    int32_t result = legacy_mktime(t);
    ReleaseMutex(lock); CloseHandle(lock);
    return result;
}
static void chicago_filetime(uint32_t *low, uint32_t *high) {
    FILETIME f; GetSystemTimeAsFileTime(&f); *low = f.dwLowDateTime; *high = f.dwHighDateTime;
}
#endif
int64_t chicago_time64(int64_t *out) {
    uint32_t lo, hi; chicago_filetime(&lo, &hi);
    uint64_t ticks = ((uint64_t)hi << 32) | lo;
    uint64_t epoch = UINT64_C(116444736000000000);
    int64_t seconds = ticks >= epoch ? (int64_t)((ticks - epoch) / 10000000U) : -(int64_t)((epoch - ticks + 9999999U) / 10000000U);
    if (out) *out = seconds;
    return seconds;
}
int chicago_localtime64(struct tm *out, const int64_t *t) {
    if (!out || !t) return EINVAL;
    if (*t < 0 || *t > INT32_MAX) return ERANGE;
    return chicago_legacy_localtime(out, (int32_t)*t);
}
int64_t chicago_mktime64(struct tm *t) {
    if (!t) { errno = EINVAL; return -1; }
    if (t->tm_year < 70 || t->tm_year > 138) { errno = ERANGE; return -1; }
    struct tm copy = *t;
    int32_t result = chicago_legacy_mktime(&copy);
    if (result == -1) { errno = ERANGE; return -1; }
    *t = copy; return result;
}
#ifndef CHICAGO_TIME_HOST
int64_t export_time64(int64_t *t) __asm__("__time64");
int64_t export_time64(int64_t *t) { return chicago_time64(t); }
int64_t export_mktime64(struct tm *t) __asm__("__mktime64");
int64_t export_mktime64(struct tm *t) { return chicago_mktime64(t); }
int (*_imp___gmtime64_s)(struct tm *, const int64_t *) = chicago_gmtime64;
int (*_imp___localtime64_s)(struct tm *, const int64_t *) = chicago_localtime64;
#endif
