#include <stdint.h>
#include <limits.h>
#include <errno.h>
#include <time.h>

int chicago_gmtime64(struct tm *out, const int64_t *value) {
    if (!out || !value) return EINVAL;
    int64_t days = *value / 86400, rem = *value % 86400;
    if (rem < 0) { rem += 86400; --days; }
    /* Limit first so the civil-calendar intermediate arithmetic cannot overflow. */
    if (days < -800000000000LL || days > 800000000000LL) return ERANGE;
    int64_t z = days + 719468;
    int64_t era = (z >= 0 ? z : z - 146096) / 146097;
    unsigned doe = (unsigned)(z - era * 146097);
    unsigned yoe = (doe - doe/1460 + doe/36524 - doe/146096) / 365;
    int64_t y = (int64_t)yoe + era * 400;
    unsigned doy = doe - (365*yoe + yoe/4 - yoe/100);
    unsigned mp = (5*doy + 2)/153;
    unsigned d = doy - (153*mp+2)/5 + 1;
    unsigned m = mp < 10 ? mp + 3 : mp - 9;
    y += m <= 2;
    if (y - 1900 < INT_MIN || y - 1900 > INT_MAX) return ERANGE;
    static const int month_days[] = {0,31,59,90,120,151,181,212,243,273,304,334};
    int leap = (y % 4 == 0 && (y % 100 != 0 || y % 400 == 0));
    out->tm_year = (int)(y - 1900); out->tm_mon = (int)m-1; out->tm_mday = (int)d;
    out->tm_yday = month_days[m-1] + (int)d-1 + (leap && m > 2);
    int wd = (int)((days + 4) % 7); out->tm_wday = wd < 0 ? wd + 7 : wd;
    out->tm_hour = (int)(rem / 3600); out->tm_min = (int)(rem / 60 % 60); out->tm_sec = (int)(rem % 60); out->tm_isdst = 0;
    return 0;
}
