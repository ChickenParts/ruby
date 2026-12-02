#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <limits.h>
#include <string.h>
#include <time.h>
int chicago_localtime64(struct tm *, const int64_t *);
int64_t chicago_mktime64(struct tm *);
int64_t chicago_time64(int64_t *);
static int calls;
int chicago_legacy_localtime(struct tm *out, int32_t t) { ++calls; memset(out, 0, sizeof(*out)); out->tm_year=70; out->tm_sec=t; return 0; }
int32_t chicago_legacy_mktime(struct tm *t) { ++calls; t->tm_sec=42; return 42; }
void chicago_filetime(uint32_t *low, uint32_t *high) { uint64_t v=116444736000000000ULL+2147483648ULL*10000000ULL; *low=(uint32_t)v; *high=(uint32_t)(v>>32); }
int main(void) { struct tm t={0}; int64_t x=-1,y=0; assert(chicago_time64(&y)==2147483648LL && y==2147483648LL); assert(chicago_localtime64(&t,&x)==ERANGE && calls==0); x=2147483648LL; assert(chicago_localtime64(&t,&x)==ERANGE && calls==0); x=42; assert(!chicago_localtime64(&t,&x) && calls==1 && t.tm_sec==42); t.tm_year=139; assert(chicago_mktime64(&t)==-1 && calls==1); t.tm_year=70; assert(chicago_mktime64(&t)==42 && calls==2 && t.tm_sec==42); return 0; }
