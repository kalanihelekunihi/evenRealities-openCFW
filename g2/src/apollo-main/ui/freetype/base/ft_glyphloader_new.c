#include <stdint.h>

extern void *g2_ft_mem_alloc(void *memory, int32_t size, int32_t *error);

int g2_ft_glyphloader_new(void *memory, void **aloader)
{
    int32_t error;
    void *loader = g2_ft_mem_alloc(memory, 96, &error);
    if (!error) {
        *(void **)loader = memory;
        *aloader = loader;
    }
    return error;
}
