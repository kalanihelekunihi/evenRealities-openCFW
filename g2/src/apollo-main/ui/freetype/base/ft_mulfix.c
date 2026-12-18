#include <stdint.h>

int32_t g2_ft_mulfix(int32_t left, int32_t right)
{
    int sign = 1;
    uint32_t a = (uint32_t)left;
    uint32_t b = (uint32_t)right;

    if (left < 0) { a = 0U - a; sign = -sign; }
    if (right < 0) { b = 0U - b; sign = -sign; }

    if (a + (b >> 8) <= 8190U)
        a = (a * b + 0x8000U) >> 16;
    else {
        uint32_t low = a & 0xffffU;
        a = (a >> 16) * b + low * (b >> 16) +
            ((low * (b & 0xffffU) + 0x8000U) >> 16);
    }

    return sign < 0 ? (int32_t)(0U - a) : (int32_t)a;
}
