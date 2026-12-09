/* Terminal content-update trigger clear, added in 2.3.0.24 (stock 0x6032f0..0x603307).
 * Clears the pending trigger bytes +0x27a/+0x27b and the trigger word +0x288 of the
 * 2.3.0.24 UI state (consumed by terminal_ui_consume_content_update_trigger 0x603308).
 * Empty below 2.3.0.24. */
#include <stdint.h>

#if G2_FW_AT_LEAST(2, 3, 0, 24)
extern uint8_t audio_terminal_ui_state_base[]; /* stock 2.3.0.24 0x2006fa18 */

void audio_terminal_ui_content_trigger_clear_6032f0(void) {
    audio_terminal_ui_state_base[0x27au] = 0u;
    audio_terminal_ui_state_base[0x27bu] = 0u;
    *(uint32_t *)(void *)(audio_terminal_ui_state_base + 0x288u) = 0u;
}
#endif
