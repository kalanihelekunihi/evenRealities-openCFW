#include <stdint.h>

void g2_ft_glyphloader_adjust_subglyphs(void *loader)
{
    uint8_t *p = (uint8_t *)loader;
    *(uint32_t *)(p + 88) = *(uint32_t *)(p + 52) + (*(uint32_t *)(p + 48) << 5);
}
