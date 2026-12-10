/* Bounded C ownership for two stock UI registry context pointers.
 * Rows 18 and 19 at 0x6a45d0/0x6a45e0 point at native RAM
 * 0x20003080/0x200030a0. Their event callbacks write a root pointer at +4.
 * Eight bytes is only the observed minimum, not the complete allocation. */
#include <stdint.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 2, 9, 22)
/* 2.2.9.22 and later: full 0x20-byte page contexts as in the stock init image
 * (+0x16 = 0x64, +0x17 = 0x01, +0x18 page event handler, +0x1c name = 0).
 * Stock RAM (gray / production):
 * 2.2.9.22 RAM 0x20003794 / 0x200037b8
 * 2.2.10.10 RAM 0x20003794 / 0x200037b8
 * 2.3.0.24 RAM 0x20003ef0 / 0x20003f14
 * The handler word stays 0 here. */
uint32_t audio_uart_registry_context_20003080[8] = {0x10fu, 0u, 0u, 0u, 0u, 0x01640000u, 0u, 0u};
uint32_t audio_uart_registry_context_200030a0[8] = {0x10bu, 0u, 0u, 0u, 0u, 0x01640000u, 0u, 0u};

_Static_assert(sizeof(audio_uart_registry_context_20003080) == 32u, "gray-screen page context");
_Static_assert(sizeof(audio_uart_registry_context_200030a0) == 32u, "production-test page context");
#else
/* stock .data init word0 = registry id (0x10f / 0x10b) */
uint32_t audio_uart_registry_context_20003080[2] = {0x10fu, 0u};
uint32_t audio_uart_registry_context_200030a0[2] = {0x10bu, 0u};

_Static_assert(sizeof(audio_uart_registry_context_20003080) == 8u,
               "gray-screen observed context minimum");
_Static_assert(sizeof(audio_uart_registry_context_200030a0) == 8u,
               "production-test observed context minimum");
#endif
