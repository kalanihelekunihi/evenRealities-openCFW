typedef struct { long x, y; } G2_FT_Vector;
extern void g2_ft_vector_unit_entry(G2_FT_Vector *vector, long angle);
long g2_ft_sin(long angle)
{
    G2_FT_Vector vector;
    g2_ft_vector_unit_entry(&vector, angle);
    return vector.y;
}
