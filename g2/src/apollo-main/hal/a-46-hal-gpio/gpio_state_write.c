/* Apollo510 GPIO output and tristate writes, stock entry 0x480fd6.
 * The two toggle modes preserve the caller's interrupt mask. */
#include <stdint.h>

uint32_t am_hal_gpio_state_write_480fd6(uint32_t pin, uint32_t mode)
{
    uint32_t bank = (pin >> 5) & 7u;
    uint32_t bit = 1u << (pin & 31u);
    uintptr_t base = 0x40010420u + 4u * bank;
    /* The stock dispatcher applies UXTB to the operation argument. */
    switch ((uint8_t)mode) {
    case 0u:
        *(volatile uint32_t *)(base + 0x38u) = bit;
        break;
    case 1u:
        *(volatile uint32_t *)(base + 0x1cu) = bit;
        break;
    case 2u: {
        uint32_t saved;
        __asm__ volatile ("mrs %0, PRIMASK\n\tcpsid i" : "=r" (saved) :: "memory");
        *(volatile uint32_t *)base ^= bit;
        __asm__ volatile ("msr PRIMASK, %0" :: "r" (saved) : "memory");
        break;
    }
    case 3u:
        *(volatile uint32_t *)(base + 0x8cu) = bit;
        break;
    case 4u:
        *(volatile uint32_t *)(base + 0x70u) = bit;
        break;
    case 5u: {
        uint32_t saved;
        __asm__ volatile ("mrs %0, PRIMASK\n\tcpsid i" : "=r" (saved) :: "memory");
        *(volatile uint32_t *)(base + 0x54u) ^= bit;
        __asm__ volatile ("msr PRIMASK, %0" :: "r" (saved) : "memory");
        break;
    }
    }
    return 0u;
}
