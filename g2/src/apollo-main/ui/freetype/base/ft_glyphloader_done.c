#include <stdint.h>

extern void g2_ft_glyphloader_reset(void *loader);
extern void g2_ft_mem_free(void *memory, void *block);

void g2_ft_glyphloader_done(void *loader)
{
    if (!loader)
        return;

    void *memory = *(void **)loader;
    g2_ft_glyphloader_reset(loader);
    g2_ft_mem_free(memory, loader);
}
