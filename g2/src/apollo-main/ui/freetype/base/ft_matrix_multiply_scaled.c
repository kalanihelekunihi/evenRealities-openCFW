#include <stdint.h>

typedef struct {
    int32_t xx, xy, yx, yy;
} G2_FT_Matrix;

extern int32_t g2_ft_muldiv(int32_t left, int32_t right, int32_t divisor);

void g2_ft_matrix_multiply_scaled(const G2_FT_Matrix *a,
                                  G2_FT_Matrix *b, int32_t scaling)
{
    if (!a || !b)
        return;

    int32_t val = (int32_t)((uint32_t)scaling << 16);
    int32_t xx = g2_ft_muldiv(a->xx, b->xx, val) +
                 g2_ft_muldiv(a->xy, b->yx, val);
    int32_t xy = g2_ft_muldiv(a->xx, b->xy, val) +
                 g2_ft_muldiv(a->xy, b->yy, val);
    int32_t yx = g2_ft_muldiv(a->yx, b->xx, val) +
                 g2_ft_muldiv(a->yy, b->yx, val);
    int32_t yy = g2_ft_muldiv(a->yx, b->xy, val) +
                 g2_ft_muldiv(a->yy, b->yy, val);
    b->xx = xx;
    b->xy = xy;
    b->yx = yx;
    b->yy = yy;
}
