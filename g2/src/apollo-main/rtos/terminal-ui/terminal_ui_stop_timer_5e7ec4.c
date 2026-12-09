/* Stock 0x5e7ec4: clear the terminal timer's 24-byte RAM context. */
#include <stdint.h>

extern void audio_uart_buffer_zero(void *, uint32_t, uint32_t);

/* 2.3.0.24 0x6067d2 clears 0x30 bytes at RAM 0x200763d8: +0 connecting-display timer, +8 voice,
 * +0x10 ASR result, +0x18 operation wait (kind +0x20, target +0x24), +0x28 session/+0x2c elapsed. */
uint8_t audio_terminal_ui_timer_state_20073c38[G2_FW_SINCE(2, 3, 0, 24, 0x30u, 0x18u)]
    __attribute__((section(".bss.opencfw.terminal.ui_timer"), aligned(4), used));
_Static_assert(sizeof audio_terminal_ui_timer_state_20073c38 == G2_FW_SINCE(2, 3, 0, 24, 0x30u, 0x18u),
               "stock terminal timer clear extent");

void audio_terminal_ui_stop_timer_5e7ec4(void) {
    audio_uart_buffer_zero(audio_terminal_ui_timer_state_20073c38, G2_FW_SINCE(2, 3, 0, 24, 0x30u, 0x18u), 0u);
}
