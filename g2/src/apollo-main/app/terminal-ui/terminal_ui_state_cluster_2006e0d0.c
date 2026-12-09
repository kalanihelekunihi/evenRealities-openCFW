/* Stock Terminal RAM cluster at 0x2006e0d0, observed reset span 0x2a0. */
#include <stdint.h>
#include "g2_fw_version.h"

/* 2.2.9.22 grows the block to 0x2a4 (terminal_ui_stop 0x5fe884 clears 0x2a4): a session-switch
 * byte flag at +0x29c, the switch tick moves to +0x2a0. */
#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24 RAM 0x2006fa18, cleared over 0x298 by 0x605b1a. New words/bytes at +0x0..+0x8 (the
 * connecting page's pending close and its code), the old fields from +0x1f4 moved down by 8, the
 * session-switch pending/tick moved to the timer context (operation-wait timer). */
#define TERMINAL_UI_STATE_SIZE 0x298
#else
#define TERMINAL_UI_STATE_SIZE G2_FW_SINCE(2, 2, 9, 22, 0x2a4, 0x2a0)
#endif

uint8_t audio_terminal_ui_state_base[TERMINAL_UI_STATE_SIZE]
    __attribute__((section(".bss.opencfw.terminal.ui_state"),used,aligned(4)));

/* These separately named stock globals are fields in the same RAM block. */
#if G2_FW_AT_LEAST(2, 3, 0, 24)
__asm__(
    ".global audio_terminal_ui_close_pending\n"
    ".set audio_terminal_ui_close_pending,audio_terminal_ui_state_base+0x004\n"
    ".size audio_terminal_ui_close_pending,1\n"
    ".global audio_terminal_ui_close_code\n"
    ".set audio_terminal_ui_close_code,audio_terminal_ui_state_base+0x008\n"
    ".size audio_terminal_ui_close_code,4\n"
    ".global audio_terminal_agent_session_ptr\n"
    ".set audio_terminal_agent_session_ptr,audio_terminal_ui_state_base+0x010\n"
    ".size audio_terminal_agent_session_ptr,4\n"
    ".global audio_terminal_session_list_notify_skip\n" /* set by the APP_START action 0x604138, consumed by 0x60ac56 */
    ".set audio_terminal_session_list_notify_skip,audio_terminal_ui_state_base+0x26c\n"
    ".size audio_terminal_session_list_notify_skip,1\n"
    ".global audio_terminal_ui_mode\n"
    ".set audio_terminal_ui_mode,audio_terminal_ui_state_base+0x26d\n"
    ".size audio_terminal_ui_mode,1\n"
    ".global audio_terminal_runtime_flag_277\n"
    ".set audio_terminal_runtime_flag_277,audio_terminal_ui_state_base+0x26e\n"
    ".size audio_terminal_runtime_flag_277,1\n"
    ".global audio_terminal_selector_loading\n"
    ".set audio_terminal_selector_loading,audio_terminal_ui_state_base+0x275\n"
    ".size audio_terminal_selector_loading,1\n"
    ".global audio_terminal_runtime_flag_27f\n"
    ".set audio_terminal_runtime_flag_27f,audio_terminal_ui_state_base+0x277\n"
    ".size audio_terminal_runtime_flag_27f,1\n"
    ".global audio_terminal_runtime_saved_session\n"
    ".set audio_terminal_runtime_saved_session,audio_terminal_ui_state_base+0x284\n"
    ".size audio_terminal_runtime_saved_session,4\n"
    ".global audio_terminal_agent_special_flag\n"
    ".set audio_terminal_agent_special_flag,audio_terminal_ui_state_base+0x28c\n"
    ".size audio_terminal_agent_special_flag,1\n"
    ".global audio_terminal_output_tracking_word\n"
    ".set audio_terminal_output_tracking_word,audio_terminal_ui_state_base+0x294\n"
    ".size audio_terminal_output_tracking_word,4\n"
);
#else
__asm__(
    ".global audio_terminal_agent_session_ptr\n"
    ".set audio_terminal_agent_session_ptr,audio_terminal_ui_state_base+0x004\n"
    ".size audio_terminal_agent_session_ptr,4\n"
    ".global audio_terminal_mode_sync_pending\n"
    ".set audio_terminal_mode_sync_pending,audio_terminal_ui_state_base+0x274\n"
    ".size audio_terminal_mode_sync_pending,1\n"
    ".global audio_terminal_ui_mode\n"
    ".set audio_terminal_ui_mode,audio_terminal_ui_state_base+0x275\n"
    ".size audio_terminal_ui_mode,1\n"
    ".global audio_terminal_runtime_flag_277\n"
    ".set audio_terminal_runtime_flag_277,audio_terminal_ui_state_base+0x277\n"
    ".size audio_terminal_runtime_flag_277,1\n"
    ".global audio_terminal_selector_loading\n"
    ".set audio_terminal_selector_loading,audio_terminal_ui_state_base+0x27d\n"
    ".size audio_terminal_selector_loading,1\n"
    ".global audio_terminal_runtime_flag_27f\n"
    ".set audio_terminal_runtime_flag_27f,audio_terminal_ui_state_base+0x27f\n"
    ".size audio_terminal_runtime_flag_27f,1\n"
    ".global audio_terminal_runtime_saved_session\n"
    ".set audio_terminal_runtime_saved_session,audio_terminal_ui_state_base+0x288\n"
    ".size audio_terminal_runtime_saved_session,4\n"
    ".global audio_terminal_agent_special_flag\n"
    ".set audio_terminal_agent_special_flag,audio_terminal_ui_state_base+0x28c\n"
    ".size audio_terminal_agent_special_flag,1\n"
    ".global audio_terminal_output_tracking\n"
    ".set audio_terminal_output_tracking,audio_terminal_ui_state_base+0x294\n"
    ".size audio_terminal_output_tracking,8\n"
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    ".global audio_terminal_session_switch_pending\n"
    ".set audio_terminal_session_switch_pending,audio_terminal_ui_state_base+0x29c\n"
    ".size audio_terminal_session_switch_pending,1\n"
    ".global audio_terminal_session_switch_tick\n"
    ".set audio_terminal_session_switch_tick,audio_terminal_ui_state_base+0x2a0\n"
    ".size audio_terminal_session_switch_tick,4\n"
#else
    ".global audio_terminal_session_switch_tick\n"
    ".set audio_terminal_session_switch_tick,audio_terminal_ui_state_base+0x29c\n"
    ".size audio_terminal_session_switch_tick,4\n"
#endif
);
#endif

_Static_assert(sizeof audio_terminal_ui_state_base==TERMINAL_UI_STATE_SIZE,"stock reset span");
