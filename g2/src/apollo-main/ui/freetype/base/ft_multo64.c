#include <stdint.h>

typedef struct {
    uint32_t lo;
    uint32_t hi;
} G2_FT_Int64;

void g2_ft_multo64(uint32_t x, uint32_t y, G2_FT_Int64 *product)
{
    uint64_t value = (uint64_t)x * (uint64_t)y;
    product->lo = (uint32_t)value;
    product->hi = (uint32_t)(value >> 32);
}
