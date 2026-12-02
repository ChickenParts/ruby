#include <assert.h>
#include <stdint.h>
#include <time.h>
int chicago_gmtime64(struct tm *, const int64_t *);
int main(void) {
 const int64_t values[] = {-2208988800LL, -1, 0, 2147483648LL, 4107542400LL, 253402300799LL};
 for (unsigned i = 0; i < sizeof(values)/sizeof(values[0]); ++i) {
  time_t t = (time_t)values[i]; struct tm expected, got;
  assert(gmtime_r(&t, &expected)); assert(chicago_gmtime64(&got, &values[i]) == 0);
  assert(got.tm_year == expected.tm_year && got.tm_mon == expected.tm_mon && got.tm_mday == expected.tm_mday && got.tm_hour == expected.tm_hour && got.tm_min == expected.tm_min && got.tm_sec == expected.tm_sec && got.tm_yday == expected.tm_yday && got.tm_wday == expected.tm_wday);
 }
 return 0;
}
