#include <stdint.h>

extern uint32_t g2_ft_div64by32(uint32_t hi, uint32_t lo, uint32_t divisor);

int32_t g2_ft_muldiv(int32_t numerator, int32_t multiplier, int32_t divisor)
{
    int sign = 1;
    uint32_t a = (uint32_t)numerator;
    uint32_t b = (uint32_t)multiplier;
    uint32_t c = (uint32_t)divisor;

    if (numerator < 0) { a = 0U - a; sign = -sign; }
    if (multiplier < 0) { b = 0U - b; sign = -sign; }
    if (divisor < 0) { c = 0U - c; sign = -sign; }

    if (!c)
        a = 0x7fffffffU;
    else if (a + b <= 129894U - (c >> 17))
        a = (a * b + (c >> 1)) / c;
    else {
        uint64_t product = (uint64_t)a * b + (c >> 1);
        uint32_t hi = (uint32_t)(product >> 32);
        uint32_t lo = (uint32_t)product;
        a = hi ? g2_ft_div64by32(hi, lo, c) : lo / c;
    }

    return sign < 0 ? (int32_t)(0U - a) : (int32_t)a;
}
