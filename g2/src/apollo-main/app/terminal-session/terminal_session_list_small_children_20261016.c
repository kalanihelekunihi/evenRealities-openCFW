/* Session selector's two small children at 0x5eca44 and 0x5ed1fa. */
#include <stdint.h>
#if G2_FW_AT_LEAST(2, 3, 0, 24)
extern uint8_t audio_terminal_session_list_notify_skip; /* UI state +0x26c */
extern void audio_terminal_pb_encode_display_state_5ceffa(uint32_t,uint32_t,uint32_t);
#else
extern void audio_terminal_ui_event_5e5484(uint32_t,uint32_t,uint32_t);
#endif

/* Stock 0x5eca44 (terminal session payload: row index, 0x5eca44..0x5eca48) */
int32_t audio_terminal_session_index_i16_5eca44(uint32_t raw) {
    return (int16_t)raw;
}
/* 2.3.0.24 0x60ac56: skipped once after the APP_START action (0x604138) opened the list. */
void audio_terminal_session_list_event_5ed1fa(void) {
#if G2_FW_AT_LEAST(2, 3, 0, 24)
    if (audio_terminal_session_list_notify_skip!=0u)
        audio_terminal_session_list_notify_skip=0u;
    else
        audio_terminal_pb_encode_display_state_5ceffa(2u,0u,0u);
#else
    audio_terminal_ui_event_5e5484(2u,0u,0u);
#endif
}
