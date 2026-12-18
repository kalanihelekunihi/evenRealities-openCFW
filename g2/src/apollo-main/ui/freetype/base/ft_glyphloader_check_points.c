#include <stdint.h>

extern void *g2_ft_mem_realloc(void *, int32_t, int32_t, int32_t, void *, int32_t *);
extern void g2_ft_glyphloader_adjust_points(void *);
extern void g2_ft_glyphloader_reset(void *);
extern void *g2_memmove(void *, const void *, uint32_t);

int32_t g2_ft_glyphloader_check_points(void *loader, uint32_t n_points,
                                        uint32_t n_contours)
{
    uint8_t *p = (uint8_t *)loader;
    void *memory = *(void **)p;
    int32_t error = 0;
    uint32_t adjust = 0;
    uint32_t old_max = *(uint32_t *)(p + 4);
    uint32_t new_max = (uint32_t)(int32_t)*(int16_t *)(p + 22) +
                       (uint32_t)(int32_t)*(int16_t *)(p + 58) + n_points;

    if (new_max > old_max) {
        new_max = (new_max + 7) & ~7u;
        if (new_max > 0x7fff)
            return 0x0a;
        *(void **)(p + 24) = g2_ft_mem_realloc(memory, 8, old_max,
                                               new_max, *(void **)(p + 24), &error);
        if (error)
            goto Exit;
        *(void **)(p + 28) = g2_ft_mem_realloc(memory, 1, old_max,
                                               new_max, *(void **)(p + 28), &error);
        if (error)
            goto Exit;
        if (p[16]) {
            void *extra = g2_ft_mem_realloc(memory, 8, old_max * 2,
                                             new_max * 2, *(void **)(p + 40), &error);
            *(void **)(p + 40) = extra;
            if (error)
                goto Exit;
            g2_memmove((uint8_t *)extra + new_max * 8,
                       (uint8_t *)extra + old_max * 8, old_max * 8);
            *(void **)(p + 44) = (uint8_t *)extra + new_max * 8;
        }
        adjust = 1;
        *(uint32_t *)(p + 4) = new_max;
    }

    old_max = *(uint32_t *)(p + 8);
    new_max = (uint32_t)(int32_t)*(int16_t *)(p + 20) +
              (uint32_t)(int32_t)*(int16_t *)(p + 56) + n_contours;
    if (new_max > old_max) {
        new_max = (new_max + 3) & ~3u;
        if (new_max > 0x7fff)
            return 0x0a;
        *(void **)(p + 32) = g2_ft_mem_realloc(memory, 2, old_max,
                                               new_max, *(void **)(p + 32), &error);
        if (error)
            goto Exit;
        adjust = 1;
        *(uint32_t *)(p + 8) = new_max;
    }
    if (adjust)
        g2_ft_glyphloader_adjust_points(loader);
Exit:
    if (error)
        g2_ft_glyphloader_reset(loader);
    return error;
}
