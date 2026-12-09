/* Stock Terminal ancillary reset at 0x5e65f8. */
#include <stdint.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 3, 0, 24)
extern uint8_t audio_terminal_ui_state_base[0x298]; /* stock 2.3.0.24 0x2006fa18 */
/* 2.3.0.24 0x604f08: also clears the "display was off" byte (+0x278). */
void audio_terminal_reset_ancillary_5e65f8(void) {
    uint8_t *state = audio_terminal_ui_state_base;
    *(uint32_t *)(void *)(state + 0x284u) = 0u;
    state[0x26eu] = 2u;
    state[0x277u] = 0u;
    state[0x278u] = 0u;
}

#else
extern uint8_t audio_terminal_ui_state_base[0x2a0]; /* stock 0x2006e0d0 */

void audio_terminal_reset_ancillary_5e65f8(void) {
    uint8_t *state = audio_terminal_ui_state_base;
    *(uint32_t *)(void *)(state + 0x288u) = 0u;
    state[0x277u] = 2u;
    state[0x27fu] = 0u;
}
#endif /* 2.3.0.24 */
