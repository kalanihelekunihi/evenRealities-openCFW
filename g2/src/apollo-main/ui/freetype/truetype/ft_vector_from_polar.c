/* FreeType 2.9.1 FT_Vector_From_Polar, using the source rotate entry. */
typedef struct {
    long x;
    long y;
} G2_FT_Vector;

extern void g2_ft_vector_rotate(G2_FT_Vector *vec, long angle);

void g2_ft_vector_from_polar(G2_FT_Vector *vec, long length, long angle)
{
    if (!vec)
        return;
    vec->x = length;
    vec->y = 0;
    g2_ft_vector_rotate(vec, angle);
}
