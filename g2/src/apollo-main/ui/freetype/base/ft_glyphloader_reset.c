#include <stdint.h>

extern void g2_ft_mem_free(void *memory, void *block);
extern void g2_ft_glyphloader_rewind(void *loader);

void g2_ft_glyphloader_reset(void *loader)
{
    uint8_t *p = (uint8_t *)loader;
    void *memory = *(void **)p;

    g2_ft_mem_free(memory, *(void **)(p + 24)); *(void **)(p + 24) = 0;
    g2_ft_mem_free(memory, *(void **)(p + 28)); *(void **)(p + 28) = 0;
    g2_ft_mem_free(memory, *(void **)(p + 32)); *(void **)(p + 32) = 0;
    g2_ft_mem_free(memory, *(void **)(p + 40)); *(void **)(p + 40) = 0;
    g2_ft_mem_free(memory, *(void **)(p + 52)); *(void **)(p + 52) = 0;
    *(void **)(p + 44) = 0;
    *(void **)(p + 4) = 0;
    *(void **)(p + 8) = 0;
    *(void **)(p + 12) = 0;
    g2_ft_glyphloader_rewind(loader);
}
