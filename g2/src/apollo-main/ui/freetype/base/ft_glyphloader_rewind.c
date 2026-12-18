#include <stdint.h>

extern void __aeabi_memcpy4(void *target, const void *source, uint32_t bytes);

void g2_ft_glyphloader_rewind(void *loader)
{
    uint8_t *base = (uint8_t *)loader + 20;
    *(uint16_t *)(base + 0) = 0;
    *(uint16_t *)(base + 2) = 0;
    *(uint32_t *)(base + 28) = 0;
    __aeabi_memcpy4((uint8_t *)loader + 56, base, 36);
}
