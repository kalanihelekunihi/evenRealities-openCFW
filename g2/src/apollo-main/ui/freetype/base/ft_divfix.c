#include <stdint.h>
typedef struct { uint32_t lo, hi; } G2_FT_Int64;
extern void g2_ft_add64(const G2_FT_Int64 *x, const G2_FT_Int64 *y, G2_FT_Int64 *z);
extern uint32_t g2_ft_div64by32(uint32_t hi, uint32_t lo, uint32_t divisor);
long g2_ft_div_fix(long numerator, long denominator)
{
    int sign = 1;
    uint32_t a = (uint32_t)numerator;
    uint32_t b = (uint32_t)denominator;
    uint32_t quotient;
    if (numerator < 0) { a = 0U - a; sign = -sign; }
    if (denominator < 0) { b = 0U - b; sign = -sign; }
    if (b == 0)
        quotient = 0x7fffffffU;
    else if (a <= 65535U - (b >> 17))
        quotient = ((a << 16) + (b >> 1)) / b;
    else {
        G2_FT_Int64 temp = { a << 16, a >> 16 };
        G2_FT_Int64 half = { b >> 1, 0 };
        g2_ft_add64(&temp, &half, &temp);
        quotient = g2_ft_div64by32(temp.hi, temp.lo, b);
    }
    return sign < 0 ? (long)(0U - quotient) : (long)quotient;
}
