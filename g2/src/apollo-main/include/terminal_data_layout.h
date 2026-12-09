/* Terminal data (audio_td_state) content-ring layout by firmware version.
 * 2.3.0.24 (td_state 0xa264 bytes): the ring is at +0x1050 with 0x208-byte entries and its
 * count at ring+0x8200; callers address it directly (the 0x597324 pointer getter is gone).
 * Below 2.3.0.24 the ring comes from audio_terminal_resource_597324() (+0x1054, 0x214-byte
 * entries, count at ring+0x8500). */
#ifndef TERMINAL_DATA_LAYOUT_H
#define TERMINAL_DATA_LAYOUT_H
#include <stdint.h>
#include "g2_fw_version.h"

#define TD_RING_COUNT_OFF G2_FW_SINCE(2, 3, 0, 24, 0x8200u, 0x8500u)
#define TD_RING_ENTRY_SIZE G2_FW_SINCE(2, 3, 0, 24, 0x208u, 0x214u)
#if G2_FW_AT_LEAST(2, 3, 0, 24)
extern uint8_t audio_td_state[];
#define TD_RING_ADDR() ((uint32_t)(uintptr_t)(audio_td_state + 0x1050u))
#else
extern uint32_t audio_terminal_resource_597324(void);
#define TD_RING_ADDR() audio_terminal_resource_597324()
#endif
#endif
