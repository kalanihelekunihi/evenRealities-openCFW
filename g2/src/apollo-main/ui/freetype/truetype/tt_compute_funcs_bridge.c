/* Keep the stock callback-dispatch entry while the pinned FreeType C body
 * occupies a four-byte-aligned slot within the same stock function span. */
extern void g2_compute_funcs_body(void *context);

void g2_compute_funcs_bridge(void *context)
{
    g2_compute_funcs_body(context);
}
