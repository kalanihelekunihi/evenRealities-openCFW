#include <stdint.h>

extern void *g2_ft_mem_realloc(void *, int32_t, int32_t, int32_t, void *, int32_t *);
extern void g2_ft_glyphloader_adjust_subglyphs(void *);

int32_t g2_ft_glyphloader_check_subglyphs(void *loader, uint32_t n_subs)
{
    uint8_t *p = (uint8_t *)loader;
    int32_t error = 0;
    uint32_t new_max = *(uint32_t *)(p + 48) + *(uint32_t *)(p + 84) + n_subs;
    uint32_t old_max = *(uint32_t *)(p + 12);
    if (new_max > old_max) {
        new_max = (new_max + 1) & ~1u;
        *(void **)(p + 52) = g2_ft_mem_realloc(*(void **)p, 32, old_max,
                                               new_max, *(void **)(p + 52), &error);
        if (!error) {
            *(uint32_t *)(p + 12) = new_max;
            g2_ft_glyphloader_adjust_subglyphs(loader);
        }
    }
    return error;
}
