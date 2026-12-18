#include <stdint.h>

extern const char g2_font_format_name[];

const char *g2_ft_get_font_format(const void *face)
{
    if (!face)
        return 0;

    const uint8_t *driver = *(const uint8_t *const *)((const uint8_t *)face + 96);
    const uint8_t *clazz = *(const uint8_t *const *)driver;
    const char *(*get_interface)(const void *, const char *) =
        *(const char *(**)(const void *, const char *))(clazz + 32);
    if (!get_interface)
        return 0;

    return get_interface(driver, g2_font_format_name);
}
