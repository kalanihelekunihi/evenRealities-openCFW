#include <stdint.h>

void g2_ft_glyphloader_adjust_points(void *loader)
{
    uint8_t *p = (uint8_t *)loader;
    int32_t n_points = *(int16_t *)(p + 22);
    int32_t n_contours = *(int16_t *)(p + 20);

    *(uint32_t *)(p + 60) = *(uint32_t *)(p + 24) + ((uint32_t)n_points << 3);
    *(uint32_t *)(p + 64) = *(uint32_t *)(p + 28) + (uint32_t)n_points;
    *(uint32_t *)(p + 68) = *(uint32_t *)(p + 32) + ((uint32_t)n_contours << 1);
    if (p[16]) {
        *(uint32_t *)(p + 76) = *(uint32_t *)(p + 40) + ((uint32_t)n_points << 3);
        *(uint32_t *)(p + 80) = *(uint32_t *)(p + 44) + ((uint32_t)n_points << 3);
    }
}
