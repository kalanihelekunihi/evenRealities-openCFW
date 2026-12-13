/* Apollo510 seven-bank GPIO interrupt clear, stock entry 0x481468.
 * Channel 2 clears both interrupt channels with the same seven-word mask. */
#include <stdint.h>

uint32_t am_hal_gpio_interrupt_clear_481468(uint32_t channel, const uint32_t *mask)
{
    if (mask == 0)
        return 6u;
    if (channel <= 2u) {
        uint32_t saved;
        __asm__ volatile ("mrs %0, PRIMASK\n\tcpsid i" : "=r" (saved) :: "memory");
        uint32_t first = channel == 1u ? 7u : 0u;
        uint32_t last = channel == 0u ? 7u : 14u;
        for (uint32_t i = first; i < last; ++i)
            *(volatile uint32_t *)(uintptr_t)(0x40010538u + 16u * i) = mask[i % 7u];
        __asm__ volatile ("msr PRIMASK, %0" :: "r" (saved) : "memory");
    }
    (void)*(volatile uint32_t *)(uintptr_t)0x40010604u;
    return 0u;
}
