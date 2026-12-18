#include <stdint.h>
extern int g2_ft_msb(uint32_t value);
uint32_t g2_ft_div64by32(uint32_t hi, uint32_t lo, uint32_t divisor)
{
    uint32_t remainder, quotient;
    int shift;
    if (hi >= divisor)
        return 0x7fffffffU;
    shift = 31 - g2_ft_msb(hi);
    remainder = (hi << shift) | (lo >> (32 - shift));
    lo <<= shift;
    quotient = remainder / divisor;
    remainder -= quotient * divisor;
    shift = 32 - shift;
    do {
        quotient <<= 1;
        remainder = (remainder << 1) | (lo >> 31);
        lo <<= 1;
        if (remainder >= divisor) {
            remainder -= divisor;
            quotient |= 1;
        }
    } while (--shift);
    return quotient;
}
