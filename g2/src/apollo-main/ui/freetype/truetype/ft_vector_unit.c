/* FreeType 2.9.1 FT_Vector_Unit, using the source pseudo-rotate entry. */
typedef struct {
    long x;
    long y;
} G2_FT_Vector;

extern long g2_trig_rotate_bridge(G2_FT_Vector *vec, long angle);

void g2_ft_vector_unit(G2_FT_Vector *vec, long angle)
{
    if (!vec)
        return;

    vec->x = 0xDBD95BL; /* FT_TRIG_SCALE >> 8 */
    vec->y = 0;
    g2_trig_rotate_bridge(vec, angle);
    vec->x = (vec->x + 0x80L) >> 8;
    vec->y = (vec->y + 0x80L) >> 8;
}
