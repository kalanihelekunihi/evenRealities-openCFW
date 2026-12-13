/* Apollo510 GPIO interrupt enable control, stock entry 0x4810b0.
 * Individual operations use a pin number; mask operations reread all seven
 * input words for each selected channel. */
#include <stdint.h>

uint32_t am_hal_gpio_interrupt_control_4810b0(uint32_t channel, uint32_t op,
                                               const void *input)
{
    if (!input || op > 3u)
        return 6u;
    uint32_t pin = 0u;
    if (op < 2u) {
        pin = *(const uint32_t *)input;
        if (pin >= 224u)
            return 5u;
    }

    uint32_t saved;
    __asm__ volatile ("mrs %0, PRIMASK\n\tcpsid i" : "=r" (saved) :: "memory");
    if (op < 2u) {
        uint32_t bank = pin >> 5;
        uint32_t bit = 1u << (pin & 31u);
        uint32_t first = channel == 1u ? 1u : 0u;
        volatile uint32_t *reg = (volatile uint32_t *)(uintptr_t)
                                 (0x40010530u + 0x70u * first + 16u * bank);
        uint32_t value = *reg;
        *reg = op == 0u ? value & ~bit : value | bit;
        if (channel == 2u) {
            reg = (volatile uint32_t *)(uintptr_t)(0x400105a0u + 16u * bank);
            value = *reg;
            *reg = op == 0u ? value & ~bit : value | bit;
        }
    } else {
        const uint32_t *masks = (const uint32_t *)input;
        for (uint32_t c = 0; c < 2u; ++c) {
            if ((c == 0u && channel == 1u) ||
                (c == 1u && channel == 0u))
                continue;
            for (uint32_t bank = 0; bank < 7u; ++bank) {
                volatile uint32_t *reg = (volatile uint32_t *)(uintptr_t)
                                         (0x40010530u + 0x70u * c + 16u * bank);
                uint32_t value = *reg;
                uint32_t mask = masks[bank];
                *reg = op == 2u ? value & ~mask : value | mask;
            }
        }
    }
    __asm__ volatile ("msr PRIMASK, %0" :: "r" (saved) : "memory");
    return 0u;
}
