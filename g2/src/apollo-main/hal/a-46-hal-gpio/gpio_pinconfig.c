/* Apollo510 pin configuration, stock entry 0x480f0c.
 * The capability bitmaps are immutable stock data at 0x768ba8 and 0x768bc4.
 * The overlay builder binds those symbols to the recovered addresses. */
#include <stdint.h>

extern const uint32_t g_gpio_ds_ext[7];
extern const uint32_t g_gpio_ds_capable[7];

uint32_t am_hal_gpio_pinconfig_480f0c(uint32_t pin, uint32_t config)
{
    if (pin >= 224u)
        return 5u;

    uint32_t bank = pin >> 5;
    uint32_t bit = 1u << (pin & 31u);
    if ((g_gpio_ds_ext[bank] & bit) == 0u) {
        if (((config >> 10u) & 3u) > 1u &&
            (g_gpio_ds_capable[bank] & bit) == 0u)
            return 7u;
    } else {
        uint32_t pull = (config >> 13u) & 7u;
        if (pull != 0u && pull != 6u && pull != 1u)
            return 7u;
    }

    uint32_t saved;
    __asm__ volatile ("mrs %0, PRIMASK\n\tcpsid i" : "=r" (saved) :: "memory");
    *(volatile uint32_t *)(uintptr_t)0x40010400u = 0x73u;
    ((volatile uint32_t *)(uintptr_t)0x40010000u)[pin] = config;
    *(volatile uint32_t *)(uintptr_t)0x40010400u = 0u;
    __asm__ volatile ("msr PRIMASK, %0" :: "r" (saved) : "memory");
    return 0u;
}
