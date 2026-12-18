/* FreeType 2.9.1 FT_Vector_Rotate, bound to the source trig helpers. */
typedef struct {
    long x;
    long y;
} G2_FT_Vector;

extern int g2_trig_prenorm(G2_FT_Vector *vec);
extern long g2_trig_rotate_bridge(G2_FT_Vector *vec, long angle);
extern long ft_trig_downscale(long value);

void g2_ft_vector_rotate(G2_FT_Vector *vec, long angle)
{
    if (!vec || !angle)
        return;

    G2_FT_Vector v = *vec;
    if (!v.x && !v.y)
        return;

    int shift = g2_trig_prenorm(&v);
    g2_trig_rotate_bridge(&v, angle);
    v.x = ft_trig_downscale(v.x);
    v.y = ft_trig_downscale(v.y);

    if (shift > 0) {
        long half = 1L << (shift - 1);
        vec->x = (v.x + half + (v.x >> 31)) >> shift;
        vec->y = (v.y + half + (v.y >> 31)) >> shift;
    } else {
        shift = -shift;
        vec->x = (long)((unsigned long)v.x << shift);
        vec->y = (long)((unsigned long)v.y << shift);
    }
}
