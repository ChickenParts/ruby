#include <math.h>
#include <stdint.h>

double _difftime64(int64_t end, int64_t begin)
{
    if (end >= begin)
        return (double)((uint64_t)end - (uint64_t)begin);
    return -(double)((uint64_t)begin - (uint64_t)end);
}

double round(double number)
{
    double integer;
    double fraction = modf(number, &integer);
    if (fraction >= 0.5)
        return integer + 1;
    if (fraction <= -0.5)
        return integer - 1;
    return integer;
}
