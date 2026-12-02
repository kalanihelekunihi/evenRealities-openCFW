// Prototypes that the R5.1.0rc27 am_devices_em9305.h declared and the R5.2.0 header in the tree dropped.
// Force-included (-include) when building the vendored R5.1.0rc27 am_devices_em9305.c.
#ifndef EM9305_R51_COMPAT_H
#define EM9305_R51_COMPAT_H
// Stock keeps the am_util_debug_printf strings ("EM9305 reset status", "HCI TX Error", ...) and calls
// am_util_stdio_printf 0x4733ee for them, so the stock build had AM_DEBUG_PRINTF defined.
#ifndef AM_DEBUG_PRINTF
#define AM_DEBUG_PRINTF 1
#endif
#include <stdint.h>
#include <stdbool.h>
void am_devices_em9305_request_counter_set(bool bIncrement);
uint32_t am_devices_em9305_request_counter_get(void);
#endif
