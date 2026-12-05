/* Final bytes of the native UI ctx (deinit clear at 0x5b156c: 0xac, tail 0x17; 2.2.9.22 0x5c6aac: 0xbc,
 * tail 0x27). Placed right after the extension by g2-apollo-main.ld; aligned(1) so it is not padded. */
#include <stdint.h>

__attribute__((used, aligned(1), section(".g2_conversate_ui_deinit_tail_200713fd")))
uint8_t audio_conversate_ui_deinit_tail_200713fd[G2_FW_SINCE(2, 2, 9, 22, 0x27u, 0x17u)];
