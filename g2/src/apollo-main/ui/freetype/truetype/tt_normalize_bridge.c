/* Preserve the stock Normalize entry while its pinned FreeType C body
 * occupies unused space after source-built SetSuperRound.  The stock
 * function returns SUCCESS (zero) for every input, including (0, 0). */
extern unsigned char g2_normalize_body(long x, long y, void *result);

unsigned char g2_normalize_bridge(long x, long y, void *result)
{
    g2_normalize_body(x, y, result);
    return 0;
}
