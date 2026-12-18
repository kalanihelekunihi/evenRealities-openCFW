/* Keep the two stock callback entries while their pinned FreeType C bodies
 * occupy unused space after source-built SetSuperRound. */
extern long g2_project_body(void *exec, long dx, long dy);
extern long g2_dual_project_body(void *exec, long dx, long dy);

long g2_project_bridge(void *exec, long dx, long dy)
{
    return g2_project_body(exec, dx, dy);
}

long g2_dual_project_bridge(void *exec, long dx, long dy)
{
    return g2_dual_project_body(exec, dx, dy);
}
