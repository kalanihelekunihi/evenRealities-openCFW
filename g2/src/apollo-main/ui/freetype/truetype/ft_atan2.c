/* FreeType 2.9.1 FT_Atan2, bound to source trig helpers. */
typedef struct {
    long x;
    long y;
} G2_FT_Vector;

extern int g2_trig_prenorm(G2_FT_Vector *vec);
extern void ft_trig_pseudo_polarize(G2_FT_Vector *vec);

long g2_ft_atan2(long dx, long dy)
{
    if (!dx && !dy)
        return 0;

    G2_FT_Vector v = {dx, dy};
    g2_trig_prenorm(&v);
    ft_trig_pseudo_polarize(&v);
    return v.y;
}
