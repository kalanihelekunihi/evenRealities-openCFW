/* Stock Terminal query-notification return at 0x5e6620. */
#include <stdint.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24 terminal_ui_restore_notification_return_state 0x604f2c: the result area slides
 * out (0x60c34e); a saved state 0 now closes through the MENU_EXIT action 0x603cbc, and
 * when +0x278 is set the menu display is switched off again (0x46482e). */
#include "terminal_ui_state_layout.h"

extern uint8_t audio_terminal_ui_state_base[TUI_SIZE]; /* stock 2.3.0.24 0x2006fa18 */
extern void audio_terminal_ui_stop_service_e_5ec9c0(void);
extern void audio_terminal_reset_ancillary_5e65f8(void);
extern int32_t audio_terminal_ui_action_603cbc(uint32_t old_state, uint32_t reason);
extern int32_t audio_terminal_ui_action_5e57c6(uint32_t old_state, uint32_t payload);
extern void menu_display_off_46482e(void);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t, const char *, const char *, const char *,
                               uint32_t, const char *, ...);
extern uint32_t compressed_log_output(uint32_t, const char *, const char *, ...);

static const char module[] = "terminal.ui";
static const char path[] = G2_STOCK_ROOT "\\app\\gui\\terminal\\terminal_ui.c";
static const char function[] = "terminal_ui_restore_notification_return_state";
static const char message[] = "query notification dismissed: restore_state=%d";
static const char compact[] = "[terminal.ui]query notification dismissed: restore_state=%d";

int32_t audio_terminal_ui_restore_query_5e6620(uint32_t old_state) {
    uint8_t saved = audio_terminal_ui_state_base[TUI_OFF(0x277u)];
    uint8_t display_off = audio_terminal_ui_state_base[0x278u]; /* 2.3.0.24 field */
    audio_terminal_ui_stop_service_e_5ec9c0();
    audio_terminal_reset_ancillary_5e65f8();
    if (saved == 0u) {
        (void)audio_terminal_ui_action_603cbc((uint8_t)old_state, 0u);
    } else if (saved != 2u && saved != 7u && saved != 11u && saved != 12u) {
        (void)audio_terminal_ui_action_5e57c6((uint8_t)old_state, 0u);
        saved = 2u;
    }
    if (display_off != 0u && saved != 0u)
        menu_display_off_46482e();
    if ((audio_log_flags() & 2u) != 0u)
        audio_log_extended(3u, module, path, function, 0x5afu, message, saved);
    if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
        (void)compressed_log_output(0x0c400000u, compact, compact, saved);
    return (int32_t)((uint32_t)saved + 1u);
}

#else
extern uint8_t audio_terminal_ui_state_base[0x2a0]; /* stock 0x2006e0d0 */
extern void audio_terminal_ui_stop_service_e_5ec9c0(void);
extern void audio_terminal_reset_ancillary_5e65f8(void);
extern int32_t audio_terminal_ui_action_5e5442(uint32_t old_state, uint32_t payload);
extern int32_t audio_terminal_ui_action_5e57c6(uint32_t old_state, uint32_t payload);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t, const char *, const char *, const char *,
                               uint32_t, const char *, ...);
extern uint32_t compressed_log_output(uint32_t, const char *, const char *, ...);

static const char module[] = "terminal.ui";
static const char path[] = G2_STOCK_ROOT "\\app\\gui\\terminal\\terminal_ui.c";
static const char function[] = "terminal_ui_restore_notification_return_state";
static const char message[] = "query notification dismissed: restore_state=%d";
static const char compact[] = "[terminal.ui]query notification dismissed: restore_state=%d";

int32_t audio_terminal_ui_restore_query_5e6620(uint32_t old_state) {
    uint8_t saved = audio_terminal_ui_state_base[0x277u];
    audio_terminal_ui_stop_service_e_5ec9c0();
    audio_terminal_reset_ancillary_5e65f8();
    if (saved == 0u) {
        (void)audio_terminal_ui_action_5e5442((uint8_t)old_state, 0u);
    } else if (saved != 2u && saved != 7u && saved != 11u && saved != 12u) {
        (void)audio_terminal_ui_action_5e57c6((uint8_t)old_state, 0u);
        saved = 2u;
    }
    if ((audio_log_flags() & 2u) != 0u)
        audio_log_extended(3u, module, path, function, 0x5ffu, message, saved);
    if ((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u)
        (void)compressed_log_output(0x0c400000u, compact, compact, saved);
    return (int32_t)((uint32_t)saved + 1u);
}
#endif /* 2.3.0.24 */
