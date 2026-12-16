#include <stdint.h>

/* Stock 2.2.6.10 reads the supported advertising set count at +0x91.
 * The pinned Cordio header places this field at +0x94, so use the recovered
 * stock layout for this bounded provider. */
extern uint8_t hciCoreCb[];

uint8_t HciLeAdvExtSupported(void)
{
    return hciCoreCb[0x91] != 0;
}
