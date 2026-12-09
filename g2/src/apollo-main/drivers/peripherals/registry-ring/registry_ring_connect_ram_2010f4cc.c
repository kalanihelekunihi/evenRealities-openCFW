/* Stock registry ring-connect buffer at 0x2010f4cc.
 * The 0x850-byte reservation reaches, but does not include, the state byte.
 * 2.3.0.24: buffer 0x20108720, state 0x20108fa4, so 0x884 bytes, the size the
 * RX parser (0x5eb9aa) zeroes before decoding the larger terminal message. */
#include <stdint.h>
#include "g2_fw_version.h"

#define RING_CONNECT_BUFFER_SIZE G2_FW_SINCE(2, 3, 0, 24, 0x884u, 0x850u)

uint8_t audio_registry_ring_connect_buffer[RING_CONNECT_BUFFER_SIZE]
    __attribute__((section(".bss.opencfw.registry.ring_connect_buffer"), used, aligned(4)));
_Static_assert(sizeof audio_registry_ring_connect_buffer == RING_CONNECT_BUFFER_SIZE,
               "stock buffer-to-state interval");
