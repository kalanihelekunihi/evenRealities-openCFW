#include <stdint.h>

extern void g2_ft_glyphloader_adjust_points(void *);
extern void g2_ft_glyphloader_adjust_subglyphs(void *);

void g2_ft_glyphloader_prepare(void *loader)
{
    uint8_t *p = (uint8_t *)loader;
    *(uint32_t *)(p + 56) = 0;
    *(uint32_t *)(p + 84) = 0;
    g2_ft_glyphloader_adjust_points(loader);
    g2_ft_glyphloader_adjust_subglyphs(loader);
}
