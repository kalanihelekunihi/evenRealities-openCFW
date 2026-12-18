#include <stdint.h>

typedef struct {
    uint32_t lo, hi;
} G2_FT_Int64;

extern void g2_ft_multo64(uint32_t left, uint32_t right,
                          G2_FT_Int64 *product);

#define ABS_BITS(value) ((value) < 0 ? 0U - (uint32_t)(value) : (uint32_t)(value))

int g2_ft_corner_orientation(int32_t in_x, int32_t in_y,
                             int32_t out_x, int32_t out_y)
{
    uint32_t a = ABS_BITS(in_x) + ABS_BITS(out_y);
    uint32_t b = ABS_BITS(in_y) + ABS_BITS(out_x);

    if ((int32_t)a < 131072 && (int32_t)b < 131072) {
        int32_t z1 = (int32_t)((uint32_t)in_x * (uint32_t)out_y);
        int32_t z2 = (int32_t)((uint32_t)in_y * (uint32_t)out_x);
        return (z1 > z2) - (z1 < z2);
    }

    G2_FT_Int64 z1, z2;
    g2_ft_multo64((uint32_t)in_x, (uint32_t)out_y, &z1);
    g2_ft_multo64((uint32_t)in_y, (uint32_t)out_x, &z2);
    if (z1.hi != z2.hi)
        return z1.hi > z2.hi ? 1 : -1;
    return (z1.lo > z2.lo) - (z1.lo < z2.lo);
}
