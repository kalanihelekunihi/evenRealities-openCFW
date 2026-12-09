/* Stock Terminal processing-response action at 0x5e583c (2.3.0.24: terminal_ui_show_thinking 0x60421a). */
#include <stdint.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24 terminal_ui_show_thinking 0x60421a (a helper of the restore and notification paths,
 * no FSM cell): branches on the current session status (td_record_status_read 0x602940).
 * Status 2 or 3 shows the thinking header, or replays the pending content update when the
 * payload carries one (payload != ~0); any other status switches to the processing output. */
#include "terminal_ui_state_layout.h"
#include "terminal_i18n.h"

extern uint8_t audio_terminal_ui_state_base[TUI_SIZE]; /* stock 2.3.0.24 0x2006fa18 */
extern uint8_t audio_terminal_output_style_20003f80[]; /* stock 2.3.0.24 RAM 0x20004e74 */
extern uint8_t audio_td_record_status_read(void);      /* 0x602940 */
extern void audio_terminal_ui_stop_service_a_5eceb2(void);
extern void audio_terminal_reset_display_5e4c84(uint32_t enabled);
extern void audio_uart_page_43dfa4(uint32_t object, uint32_t flag);
extern uint32_t audio_terminal_set_label_style_5e482a(uint32_t object,
                                                       const void *style,
                                                       uint32_t count,
                                                       uint32_t duration);
extern void audio_uart_page_49942e(uint32_t object, uint32_t text);
extern void audio_terminal_elapsed_refresh_5e4902(void);
extern void audio_terminal_control_flags_5e4a6e(uint32_t, uint32_t); /* consume_content_update_trigger 0x603308 */
extern uint32_t audio_terminal_select_output_mode_core_5ea270(uint32_t payload);
extern void audio_terminal_output_start_5e4920(void);

static const char empty_text[] = "";

static uint32_t word(uint32_t offset) {
    return *(const uint32_t *)(const void *)(audio_terminal_ui_state_base + offset);
}

int32_t audio_terminal_ui_action_5e583c(uint32_t old_state,
                                         uint32_t event_payload) {
    (void)old_state;
    uint8_t status = audio_td_record_status_read();
    audio_terminal_ui_stop_service_a_5eceb2();
    audio_terminal_reset_display_5e4c84(0u);
    if (status == 2u || status == 3u) {
        if (event_payload != 0xffffffffu) {
            audio_terminal_control_flags_5e4a6e(0u, event_payload & 0x0fffffffu);
        } else if (word(TUI_OFF(0x1ccu)) != 0u && word(TUI_OFF(0x1d0u)) != 0u &&
                   word(TUI_OFF(0x1d4u)) != 0u && word(TUI_OFF(0x1dcu)) != 0u) {
            audio_uart_page_43dfa4(word(TUI_OFF(0x1ccu)), 1u);
            (void)audio_terminal_set_label_style_5e482a(
                word(TUI_OFF(0x1d0u)), audio_terminal_output_style_20003f80, 6u, 0x64u);
            if (audio_terminal_ui_state_base[0x27au] != 0u)
                (void)audio_terminal_select_output_mode_core_5ea270(audio_terminal_ui_state_base[0x27bu]);
            else
                audio_uart_page_49942e(word(TUI_OFF(0x1d4u)), (uint32_t)(uintptr_t)empty_text);
            audio_uart_page_49942e(word(TUI_OFF(0x1dcu)),
                                    (uint32_t)(uintptr_t)TUI_TEXT(0, "ID_TERMINAL_TAP_HOLD_TO_STOP"));
            audio_terminal_elapsed_refresh_5e4902();
        }
    } else {
        audio_terminal_output_start_5e4920();
    }
    uint32_t root = word(TUI_OFF(0u));
    if (root != 0u)
        audio_uart_page_43dfa4(root, 1u);
    return 0;
}

#else
extern uint8_t audio_terminal_ui_state_base[0x2a0]; /* stock 0x2006e0d0 */
extern uint8_t audio_terminal_output_style_20003f80[]; /* stock RAM */
extern void audio_terminal_ui_stop_service_a_5eceb2(void);
extern void audio_terminal_reset_display_5e4c84(uint32_t enabled);
extern void audio_uart_page_43dfa4(uint32_t object, uint32_t flag);
extern void audio_terminal_processing_prepare_5ea30c(void);
extern uint32_t audio_terminal_set_label_style_5e482a(uint32_t object,
                                                       const void *style,
                                                       uint32_t count,
                                                       uint32_t duration);
extern void audio_uart_page_49942e(uint32_t object, uint32_t text);
extern void audio_terminal_elapsed_refresh_5e4902(void);

static const char thinking_text[] = "Thinking...";
static const char stop_response_text[] = "[Tap & hold to stop response]";

static uint32_t word(uint32_t offset) {
    return *(const uint32_t *)(const void *)(audio_terminal_ui_state_base + offset);
}

int32_t audio_terminal_ui_action_5e583c(uint32_t old_state,
                                         uint32_t event_payload) {
    (void)old_state;
    (void)event_payload;
    audio_terminal_ui_stop_service_a_5eceb2();
    audio_terminal_reset_display_5e4c84(0u);
    if (word(0x1ccu) != 0u && word(0x1d0u) != 0u &&
        word(0x1d4u) != 0u && word(0x1dcu) != 0u) {
        audio_uart_page_43dfa4(word(0x1ccu), 1u);
        audio_terminal_processing_prepare_5ea30c();
        (void)audio_terminal_set_label_style_5e482a(
            word(0x1d0u), audio_terminal_output_style_20003f80, 6u, 0x64u);
        audio_uart_page_49942e(word(0x1d4u),
                                (uint32_t)(uintptr_t)thinking_text);
        audio_uart_page_49942e(word(0x1dcu),
                                (uint32_t)(uintptr_t)stop_response_text);
        audio_terminal_elapsed_refresh_5e4902();
    }
    uint32_t root = word(0u);
    if (root != 0u)
        audio_uart_page_43dfa4(root, 1u);
    return 0;
}
#endif /* 2.3.0.24 */
