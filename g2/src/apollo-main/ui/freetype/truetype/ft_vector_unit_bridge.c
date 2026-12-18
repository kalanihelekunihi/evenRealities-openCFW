/* Preserve the stock FT_Vector_Unit entry while its C body occupies
 * an unused aligned tail after source-built Compute_Round. */
extern void g2_ft_vector_unit_body(void *vec, long angle);

void g2_ft_vector_unit_entry(void *vec, long angle)
{
    g2_ft_vector_unit_body(vec, angle);
}
