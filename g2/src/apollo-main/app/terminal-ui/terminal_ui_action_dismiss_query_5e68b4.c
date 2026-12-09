/* Stock Terminal FSM query-dismiss action 0x5e68b4. */
#include <stdint.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24 0x605158: besides marking the query dismissed (0x602994) the app is told
 * (APP_PbTerminalTxEncodeAwaitUserDismiss 0x5ec30c); the session is UI+0x284. */
extern uint8_t audio_terminal_ui_state_base[0x298]; /* stock 2.3.0.24 0x2006fa18 */
extern void audio_td_dismiss_query_notification(uint32_t session);
extern uint32_t audio_terminal_await_user_dismiss_5ec30c(uint32_t session);
extern int32_t audio_terminal_ui_restore_query_5e6620(uint32_t old_state);

int32_t audio_terminal_ui_action_5e68b4(uint32_t old_state,
                                         uint32_t event_payload) {
    if (event_payload != 1u) {
        audio_td_dismiss_query_notification(
            *(const uint32_t *)(const void *)(audio_terminal_ui_state_base + 0x284u));
        (void)audio_terminal_await_user_dismiss_5ec30c(
            *(const uint32_t *)(const void *)(audio_terminal_ui_state_base + 0x284u));
    }
    return audio_terminal_ui_restore_query_5e6620((uint8_t)old_state);
}

#else
extern uint8_t audio_terminal_ui_state_base[0x2a0]; /* stock 0x2006e0d0 */
extern void audio_td_dismiss_query_notification(uint32_t session);
extern int32_t audio_terminal_ui_restore_query_5e6620(uint32_t old_state);

int32_t audio_terminal_ui_action_5e68b4(uint32_t old_state,
                                         uint32_t event_payload) {
    if (event_payload != 1u) {
        uint32_t session = *(const uint32_t *)(const void *)
            (audio_terminal_ui_state_base + 0x288u);
        audio_td_dismiss_query_notification(session);
    }
    return audio_terminal_ui_restore_query_5e6620((uint8_t)old_state);
}
#endif /* 2.3.0.24 */
