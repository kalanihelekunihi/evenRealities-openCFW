/* Keep the stock entry address while the pinned FreeType body occupies the
 * unused tail of the preceding Direct_Move stock span.  The linker binds
 * g2_ins_goto_body to that source-built body in the hybrid image. */
extern int g2_ins_goto_body(void *exec, int range, long ip);

int g2_ins_goto_bridge(void *exec, int range, long ip)
{
    return g2_ins_goto_body(exec, range, ip);
}
