/* Apollo510 seven-bank GPIO interrupt status, stock entry 0x4812f6.
 * Channel 0 and 1 have seven banks each; invalid channels return status 6. */
#include <stdbool.h>
#include <stdint.h>

uint32_t am_hal_gpio_interrupt_status_get_4812f6(uint32_t channel, bool enabled_only,
                                                  uint32_t *mask)
{
    uint32_t saved;
    __asm__ volatile ("mrs %0, PRIMASK\n\tcpsid i" : "=r" (saved) :: "memory");
    uint32_t result = 0u;
    if (channel < 2u) {
        uintptr_t base = 0x40010530u + 0x70u * channel;
        for (uint32_t i = 0; i < 7u; ++i) {
            uint32_t enabled = enabled_only ? *(volatile uint32_t *)(base + 16u*i) : UINT32_MAX;
            mask[i] = *(volatile uint32_t *)(base + 16u*i + 4u) & enabled;
        }
    } else {
        result = 6u;
    }
    __asm__ volatile ("msr PRIMASK, %0" :: "r" (saved) : "memory");
    return result;
}
