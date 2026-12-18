#include <stdint.h>

typedef struct {
    int32_t x, y;
} G2_FT_Vector;

typedef struct {
    int32_t xx, xy, yx, yy;
} G2_FT_Matrix;

extern int32_t g2_ft_muldiv(int32_t left, int32_t right, int32_t divisor);

void g2_ft_vector_transform_scaled(G2_FT_Vector *vector,
                                   const G2_FT_Matrix *matrix,
                                   int32_t scaling)
{
    int32_t val = (int32_t)((uint32_t)scaling << 16);
    if (!vector || !matrix)
        return;

    int32_t x = g2_ft_muldiv(vector->x, matrix->xx, val) +
                g2_ft_muldiv(vector->y, matrix->xy, val);
    int32_t y = g2_ft_muldiv(vector->x, matrix->yx, val) +
                g2_ft_muldiv(vector->y, matrix->yy, val);
    vector->x = x;
    vector->y = y;
}
