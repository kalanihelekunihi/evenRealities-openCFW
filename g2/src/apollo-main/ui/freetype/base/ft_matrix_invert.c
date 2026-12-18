#include <stdint.h>

typedef struct {
    int32_t xx, xy, yx, yy;
} G2_FT_Matrix;

extern int32_t g2_ft_mulfix(int32_t left, int32_t right);
extern int32_t g2_ft_divfix(int32_t left, int32_t right);

int g2_ft_matrix_invert(G2_FT_Matrix *matrix)
{
    int32_t delta, xx, yy;

    if (!matrix)
        return 6;

    delta = g2_ft_mulfix(matrix->xx, matrix->yy) -
            g2_ft_mulfix(matrix->xy, matrix->yx);
    if (!delta)
        return 6;

    matrix->xy = -g2_ft_divfix(matrix->xy, delta);
    matrix->yx = -g2_ft_divfix(matrix->yx, delta);
    xx = matrix->xx;
    yy = matrix->yy;
    matrix->xx = g2_ft_divfix(yy, delta);
    matrix->yy = g2_ft_divfix(xx, delta);
    return 0;
}
