/* Apollo terminal_machine_handler callbacks at native ROM 0x72eb78.
 * Function pointers are relocations; final ROM placement is separate. */
#include <stdint.h>
#include "g2_fw_version.h"

typedef uint32_t (*audio_terminal_command_handler)(const void *,uint32_t);
#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24 table 0x73b6ac (pool 0x608860): 16 entries, entry 0 NULL; order of the event names. */
extern uint32_t audio_terminal_action_open_607224(const void *,uint32_t);
extern uint32_t audio_terminal_action_close_6073d2(const void *,uint32_t);
extern uint32_t audio_terminal_command_5e8e6c(const void *,uint32_t);
extern uint32_t audio_terminal_action_session_state_update_6075b6(const void *,uint32_t);
extern uint32_t audio_terminal_action_content_upsert_607798(const void *,uint32_t);
extern uint32_t audio_terminal_command_5e9900(const void *,uint32_t);
extern uint32_t audio_terminal_command_5e9ab8(const void *,uint32_t);
extern uint32_t audio_terminal_command_5e9b08(const void *,uint32_t);
extern uint32_t audio_terminal_command_5e9c78(const void *,uint32_t);
extern uint32_t audio_terminal_command_5e9e62(const void *,uint32_t);
extern uint32_t audio_terminal_command_5e9ec8(const void *,uint32_t);
extern uint32_t audio_terminal_action_new_session_start_60807c(const void *,uint32_t);
extern uint32_t audio_terminal_action_session_change_608284(const void *,uint32_t);
extern uint32_t audio_terminal_action_content_sync_608338(const void *,uint32_t);
extern uint32_t audio_terminal_action_agent_filter_sync_608638(const void *,uint32_t);

const audio_terminal_command_handler audio_terminal_command_handlers[16]={
    0,
    audio_terminal_action_open_607224,
    audio_terminal_action_close_6073d2,
    audio_terminal_command_5e8e6c,
    audio_terminal_action_session_state_update_6075b6,
    audio_terminal_action_content_upsert_607798,
    audio_terminal_command_5e9900,
    audio_terminal_command_5e9ab8,
    audio_terminal_command_5e9b08,
    audio_terminal_command_5e9c78,
    audio_terminal_command_5e9e62,
    audio_terminal_command_5e9ec8,
    audio_terminal_action_new_session_start_60807c,
    audio_terminal_action_session_change_608284,
    audio_terminal_action_content_sync_608338,
    audio_terminal_action_agent_filter_sync_608638,
};
#else
extern uint32_t audio_terminal_command_5e8846(const void *,uint32_t);
extern uint32_t audio_terminal_command_5e8c48(const void *,uint32_t);
extern uint32_t audio_terminal_command_5e8e6c(const void *,uint32_t);
extern uint32_t audio_terminal_command_5e9064(const void *,uint32_t);
extern uint32_t audio_terminal_command_5e9390(const void *,uint32_t);
extern uint32_t audio_terminal_command_5e9900(const void *,uint32_t);
extern uint32_t audio_terminal_command_5e9ab8(const void *,uint32_t);
extern uint32_t audio_terminal_command_5e9b08(const void *,uint32_t);
extern uint32_t audio_terminal_command_5e9c78(const void *,uint32_t);
extern uint32_t audio_terminal_command_5e9e62(const void *,uint32_t);
extern uint32_t audio_terminal_command_5e9ec8(const void *,uint32_t);
extern uint32_t audio_terminal_command_5e9f74(const void *,uint32_t);

const audio_terminal_command_handler audio_terminal_command_handlers[13]={
    0,
    audio_terminal_command_5e8846,
    audio_terminal_command_5e8c48,
    audio_terminal_command_5e8e6c,
    audio_terminal_command_5e9064,
    audio_terminal_command_5e9390,
    audio_terminal_command_5e9900,
    audio_terminal_command_5e9ab8,
    audio_terminal_command_5e9b08,
    audio_terminal_command_5e9c78,
    audio_terminal_command_5e9e62,
    audio_terminal_command_5e9ec8,
    audio_terminal_command_5e9f74,
};
#endif
