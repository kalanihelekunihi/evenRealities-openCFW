/* Native terminal agent event-token helpers 0x5e5166 and 0x5e51b0. */
#include <stdint.h>
#include "g2_fw_version.h"

extern void *audio_terminal_agent_session_ptr; /* RAM 0x2006e0d4, state-base +4 */
extern uint8_t audio_terminal_agent_special_flag; /* RAM 0x2006e35c, +0x28c */
extern int32_t audio_uart_lv_obj_y_44e498(void *);

/* Stock 0x5E5166 (terminal_agent_text_token) */
uint32_t audio_terminal_agent_text_token(uint8_t kind, uint16_t length) {
    uint32_t scroll = 0u;
    if (audio_terminal_agent_session_ptr != 0) {
        int32_t y = audio_uart_lv_obj_y_44e498(audio_terminal_agent_session_ptr);
        if (y >= 0) scroll = (uint32_t)y;
    }
    return ((uint32_t)(kind & 15u) << 20) |
           ((uint32_t)(length & 63u) << 24) |
           (audio_terminal_agent_special_flag != 0u ? 0x40000000u : 0u) |
           (scroll & 0xffffu);
}

#if !G2_FW_AT_LEAST(2, 3, 0, 24)
/* Stock 0x5E51B0 (terminal_agent_trigger_token). */
/* Not in 2.3.0.24: its only caller, the older terminal command handler, is not built there, and the token
 * is computed inline at 0x602050 ((flags & 7) | tick << 4) and 0x607738 (plus bit 3). */
uint32_t audio_terminal_agent_trigger_token(uint32_t flags, uint32_t tick) {
    return (flags & 15u) | (tick << 4);
}
#endif
