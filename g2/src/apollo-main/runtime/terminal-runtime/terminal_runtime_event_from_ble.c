/* Apollo terminal runtime-event mapper, native 0x5e50ea. */
#include <stdint.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24 0x603b98 (functions.tsv still names it terminal_runtime_event_from_ble; it is
 * the view-restore dispatcher now): instead of returning an FSM event code it shows the
 * view itself and returns an FSM result (state + 1).  Order: pending query (halfword at
 * store +0xc0a) -> query_show 0x604d0c, result 10; candidate session (when asked) ->
 * saved at UI +0x284, query_notification_show 0x604e50, result 11; current status 2/3/4
 * (0x603aea) or 5 -> show_thinking 0x60421a, result 8; else show_waiting_input 0x604184,
 * result 3. */
extern uint8_t audio_td_state[];
extern uint32_t audio_terminal_candidate_session_for_runtime(void); /* 0x603b0a */
extern uint8_t audio_td_record_status_read(void);                    /* 0x602940 */
extern uint32_t audio_terminal_runtime_saved_session;                /* UI +0x284 */
extern int32_t audio_terminal_ui_action_5e641c(uint32_t, uint32_t);  /* 0x604d0c */
extern int32_t audio_terminal_ui_action_5e6548(uint32_t, uint32_t);  /* 0x604e50 */
extern int32_t audio_terminal_ui_action_5e583c(uint32_t, uint32_t);  /* 0x60421a */
extern int32_t audio_terminal_ui_action_5e57c6(uint32_t, uint32_t);  /* 0x604184 */

/* Stock 2.3.0.24 0x603aea (also used by the input handler 0x60612c) */
uint8_t status_shows_thinking(uint8_t status);
uint8_t status_shows_thinking(uint8_t status) {
    return (uint8_t)(status == 2u || status == 3u || status == 4u);
}

int32_t audio_terminal_runtime_event_from_ble(uint8_t old_state, uint8_t use_candidate,
                                              uint32_t event_payload) {
    uint32_t candidate = 0u;
    if (*(const uint16_t *)(const void *)(audio_td_state + 0xc0au) != 0u) {
        (void)audio_terminal_ui_action_5e641c(old_state, 1u);
        return 10;
    }
    if (use_candidate != 0u)
        candidate = audio_terminal_candidate_session_for_runtime();
    if (candidate != 0u) {
        audio_terminal_runtime_saved_session = candidate;
        (void)audio_terminal_ui_action_5e6548(old_state, candidate);
        return 11;
    }
    uint8_t status = audio_td_record_status_read();
    if (status_shows_thinking(status) || status == 5u) {
        (void)audio_terminal_ui_action_5e583c(old_state, event_payload);
        return 8;
    }
    (void)audio_terminal_ui_action_5e57c6(old_state, 0u);
    return 3;
}

#else
extern uint8_t *audio_td_state_ptr_alias1(void);
extern uint8_t *audio_td_session_struct_ptr(void);
extern uint32_t audio_terminal_candidate_session_for_runtime(void); /* 0x5e505a (bl 0x5e513a) */
extern uint8_t audio_td_record_status_read(void);
extern uint32_t audio_terminal_runtime_saved_session;

/* Stock 0x5E50EA (terminal_runtime_event_from_ble) */
uint8_t audio_terminal_runtime_event_from_ble(uint8_t ble_status) {
    uint8_t *state=audio_td_state_ptr_alias1();
    uint8_t *session=audio_td_session_struct_ptr();
    if(ble_status==0u) return 2u;
    uint8_t host=state[0xa1d8u];
    if(host==1u) return 4u;
    if(host!=2u) return 3u;
    if(session!=0 && (session[0x406u]!=0u || session[0x407u]!=0u)) return 7u;
    uint32_t selected=audio_terminal_candidate_session_for_runtime();
    if(selected!=0u) {
        audio_terminal_runtime_saved_session=selected;
        return 22u;
    }
    uint8_t status=audio_td_record_status_read();
    return (status==1u || status==2u) ? 6u : 5u;
}
#endif /* 2.3.0.24 */
