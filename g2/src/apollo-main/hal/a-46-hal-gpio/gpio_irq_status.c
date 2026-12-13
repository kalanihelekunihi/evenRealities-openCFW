/* Apollo510 GPIO status for one IRQ bank, stock entry 0x481574.
 * GPIO0 uses IRQ 56..62; GPIO1 uses IRQ 125..131. */
#include <stdbool.h>
#include <stdint.h>

uint32_t am_hal_gpio_interrupt_irq_status_get_481574(uint32_t irq, bool enabled_only,
                                                     uint32_t *status)
{
    if (status == 0 || (irq - 56u > 6u && irq - 125u > 6u))
        return 6u;

    uint32_t bank = irq <= 62u ? irq - 56u : irq - 125u + 7u;
    uintptr_t base = 0x40010530u + (bank << 4);
    uint32_t primask;
    __asm__ volatile ("mrs %0, PRIMASK\n\tcpsid i" : "=r" (primask) :: "memory");
    uint32_t enabled = enabled_only ? *(volatile uint32_t *)base : UINT32_MAX;
    *status = enabled & *(volatile uint32_t *)(base + 4u);
    __asm__ volatile ("msr PRIMASK, %0" :: "r" (primask) : "memory");
    return 0u;
}
