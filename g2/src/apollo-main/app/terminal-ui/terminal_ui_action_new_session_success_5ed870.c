/* Stock Terminal new-session-result success FSM action at 0x5ed870. */
#include <stdint.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24 0x60b32c (the log names it terminal_ui_action_new_session_start): restores a
 * menu display-off, clears the system menu, sends display state 4 (new session) directly,
 * then resets as before and shows the waiting-input view. */
#include "terminal_ui_state_layout.h"

extern uint8_t audio_terminal_ui_state_base[TUI_SIZE]; /* stock 2.3.0.24 0x2006fa18 */
extern uint8_t menu_display_off_get_468c8a(void); /* menu_page.c, 2.3.0.24 0x464826 */
extern void menu_display_restore_468c92(void);   /* menu_page.c, 2.3.0.24 0x46484c */
extern void audio_terminal_system_menu_build_601bd8(uint32_t);
extern void audio_terminal_pb_encode_display_state_5ceffa(uint32_t, uint32_t, uint32_t);
extern void audio_terminal_reset_mode_5eae2c(uint32_t);
extern void audio_terminal_ui_stop_service_a_5eceb2(void);
extern int32_t audio_terminal_ui_action_5e57c6(uint32_t, uint32_t);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t, const char *, const char *, const char *,
                               uint32_t, const char *, ...);
extern uint32_t compressed_log_output(uint32_t, const char *, const char *, ...);

static const char module[] = "terminal.ui";
static const char path[] =
    G2_STOCK_ROOT "\\app\\gui\\terminal\\terminal_session_list_ui.c";
static const char function[] = "terminal_ui_action_new_session_start";
static const char message[] = "new session allowed, waiting first prompt";
static const char short_message[] =
    "[terminal.ui]new session allowed, waiting first prompt";

int32_t audio_terminal_ui_action_5ed870(uint32_t old_state,
                                         uint32_t event_payload) {
    (void)event_payload;
    if (menu_display_off_get_468c8a() != 0u)
        menu_display_restore_468c92();
    audio_terminal_system_menu_build_601bd8(0u);
    audio_terminal_pb_encode_display_state_5ceffa(4u, 0u, 0u);
    audio_terminal_reset_mode_5eae2c(4u);
    audio_terminal_ui_state_base[TUI_OFF(0x27eu)] = 0u;
    audio_terminal_ui_stop_service_a_5eceb2();
    (void)audio_terminal_ui_action_5e57c6((uint8_t)old_state, 0u);
    if ((audio_log_flags() & 2u) != 0u)
        audio_log_extended(3u, module, path, function, 0x328u, message);
    if ((audio_log_flags() & 1u) != 0u ||
        (audio_log_flags() & 4u) != 0u)
        (void)compressed_log_output(0x0c000000u, short_message,
                                    short_message);
    return 0;
}

#else
extern uint8_t audio_terminal_ui_state_base[0x2a0];
extern void audio_terminal_ui_event_5e5484(uint32_t, uint32_t, uint32_t);
extern void audio_terminal_reset_mode_5eae2c(uint32_t);
extern void audio_terminal_ui_stop_service_a_5eceb2(void);
extern int32_t audio_terminal_ui_action_5e57c6(uint32_t, uint32_t);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t, const char *, const char *, const char *,
                               uint32_t, const char *, ...);
extern uint32_t compressed_log_output(uint32_t, const char *, const char *, ...);

static const char module[] = "terminal.ui";
static const char path[] =
    G2_STOCK_ROOT "\\app\\gui\\terminal\\terminal_session_list_ui.c";
static const char function[] = "terminal_ui_action_new_session_result_success";
static const char message[] = "new session allowed, waiting first prompt";
static const char short_message[] =
    "[terminal.ui]new session allowed, waiting first prompt";

int32_t audio_terminal_ui_action_5ed870(uint32_t old_state,
                                         uint32_t event_payload) {
    (void)event_payload;
    audio_terminal_ui_event_5e5484(3u, 0u, 0u);
    audio_terminal_reset_mode_5eae2c(4u);
    audio_terminal_ui_state_base[0x27eu] = 0u;
    audio_terminal_ui_stop_service_a_5eceb2();
    (void)audio_terminal_ui_action_5e57c6((uint8_t)old_state, 0u);
    if ((audio_log_flags() & 2u) != 0u)
        audio_log_extended(3u, module, path, function, 0x262u, message);
    if ((audio_log_flags() & 1u) != 0u ||
        (audio_log_flags() & 4u) != 0u)
        (void)compressed_log_output(0x0c000000u, short_message,
                                    short_message);
    return 0;
}
#endif /* 2.3.0.24 */
