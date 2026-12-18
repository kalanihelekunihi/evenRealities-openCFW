typedef struct { long x, y; } G2_FT_Vector;
extern void g2_ft_vector_unit_entry(G2_FT_Vector *vector, long angle);
extern long g2_ft_div_fix(long numerator, long denominator);
long g2_ft_tan(long angle)
{
    G2_FT_Vector vector;
    g2_ft_vector_unit_entry(&vector, angle);
    return g2_ft_div_fix(vector.y, vector.x);
}
