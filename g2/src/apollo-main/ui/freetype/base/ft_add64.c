#include <stdint.h>
typedef struct { uint32_t lo, hi; } G2_FT_Int64;
void g2_ft_add64(const G2_FT_Int64 *x, const G2_FT_Int64 *y, G2_FT_Int64 *z)
{
    uint32_t lo = x->lo + y->lo;
    uint32_t hi = x->hi + y->hi + (lo < x->lo);
    z->lo = lo;
    z->hi = hi;
}
