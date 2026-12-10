/* Native Conversate UI callback's directly accessed RAM cells. The registry
   context reservation covers the observed first eight bytes only. */
#include <stdint.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 and later: full 0x20-byte page context as in the stock init image
 * (page 0x0b, +0x17 = 0x01, +0x18 page event handler, +0x1c name = 0).
 * Stock RAM:
 * 2.2.9.22 RAM 0x20000508
 * 2.2.10.10 RAM 0x20000508
 * 2.3.0.24 RAM 0x20000508
 * The handler word stays 0 here. */
__attribute__((used, section(".g2_conversate_registry_context_200004d8")))
uint8_t audio_uart_registry_context_200004d8[32] = {0x0bu, [0x17] = 0x01u};
_Static_assert(sizeof(audio_uart_registry_context_200004d8) == 32u, "conversate page context");
#else
__attribute__((used, section(".g2_conversate_registry_context_200004d8")))
uint8_t audio_uart_registry_context_200004d8[8] = {0x0bu}; /* stock .data init 0x200004d8 = 0b 00 00 00 00 00 00 00 */
#endif

__attribute__((used, section(".g2_conversate_ui_start_tick_20074390")))
uint32_t audio_conversate_ui_start_tick_20074390;

__attribute__((used, section(".g2_conversate_ui_app_id_200743a0")))
uint32_t audio_conversate_ui_app_id_200743a0;
