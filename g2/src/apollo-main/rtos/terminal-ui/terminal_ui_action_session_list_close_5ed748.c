/* Stock session-list close action 0x5ed748..0x5ed758. */
#include <stdint.h>
#include "g2_fw_version.h"

#if !G2_FW_AT_LEAST(2, 3, 0, 24)
extern void audio_terminal_ui_stop_service_a_5eceb2(void);
extern int32_t audio_terminal_ui_action_5e5442(uint32_t, uint32_t);

int32_t audio_terminal_ui_action_5ed748(uint32_t old_state,
                                         uint32_t event_payload) {
    (void)old_state;
    (void)event_payload;
    audio_terminal_ui_stop_service_a_5eceb2();
    return audio_terminal_ui_action_5e5442(11u, 0u);
}
#endif
