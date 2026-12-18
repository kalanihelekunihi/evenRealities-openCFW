/* Normalize a nonzero FreeType vector into the safe CORDIC range.
 * This is the stock FreeType 2.9.1 operation with explicit unsigned
 * magnitudes so the minimum signed coordinate retains its high bit. */
typedef struct {
    long x;
    long y;
} G2_FT_Vector;

extern int FT_MSB(unsigned long value);

int g2_trig_prenorm(G2_FT_Vector *vec)
{
    long x = vec->x;
    long y = vec->y;
    unsigned long ux = x < 0 ? -(unsigned long)x : (unsigned long)x;
    unsigned long uy = y < 0 ? -(unsigned long)y : (unsigned long)y;
    int shift = 29 - FT_MSB(ux | uy);

    if (shift >= 0) {
        vec->x = (long)((unsigned long)x << shift);
        vec->y = (long)((unsigned long)y << shift);
    } else {
        vec->x = x >> -shift;
        vec->y = y >> -shift;
    }
    return shift;
}
