#include <stdint.h>

extern void *g2_ft_mem_qrealloc(void *memory, int32_t item_size,
                                int32_t old_count, int32_t new_count,
                                void *block, int32_t *error);
extern void g2_ft_glyphloader_adjust_points(void *loader);

int g2_ft_glyphloader_create_extra(void *loader)
{
    uint8_t *p = (uint8_t *)loader;
    int32_t error = 0;
    uint32_t max_points = *(uint32_t *)(p + 4);
    void *extra = g2_ft_mem_qrealloc(*(void **)p, 8, 0,
                                     (int32_t)(max_points * 2), 0, &error);
    *(void **)(p + 40) = extra;
    if (!error) {
        p[16] = 1;
        *(uint32_t *)(p + 44) = (uint32_t)(uintptr_t)extra + (max_points << 3);
        g2_ft_glyphloader_adjust_points(loader);
    }
    return error;
}
