/* Preserve the stock pseudo-rotate entry and return register while the
 * pinned FreeType body occupies the aligned remainder of its function. */
extern void g2_trig_rotate_body(void *vector, long theta);

long g2_trig_rotate_bridge(void *vector, long theta)
{
    g2_trig_rotate_body(vector, theta);
    return 1;
}
