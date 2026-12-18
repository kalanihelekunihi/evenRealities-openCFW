/* Preserve the stock callback entry while the pinned FreeType C body occupies
 * unused space after the source-built Direct_Move_X callback. */
extern long g2_round_half_body(void *exec, long distance, long compensation);

long g2_round_half_bridge(void *exec, long distance, long compensation)
{
    return g2_round_half_body(exec, distance, compensation);
}
