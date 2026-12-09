/* Stock Terminal content-update trigger handler 0x5e4a6e. */
#include <stdint.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24 0x603308 terminal_ui_status_switch_to_processing_thinking (the 2.3.0.24 FSM actions
 * call it where older builds consumed the content-update trigger): show the thinking row and
 * switch the thinking word at most every 2000 ticks; on a switch, sync the word to the host
 * when this side is the primary (role 1) and a session is current (td+0x9534). */
#include "terminal_i18n.h"
extern uint8_t audio_terminal_ui_state_base[0x298]; /* stock 0x2006fa18 */
extern uint8_t audio_td_state[]; /* stock 0x20108fac; current session at +0x9534 */
extern uint8_t audio_terminal_output_style_20003f80[];
extern void audio_lv_obj_invalidate_43dfa4(uint32_t, uint32_t); /* lv_obj_remove_flag */
extern uint32_t audio_terminal_set_label_style_5e482a(uint32_t, const void *,
                                                       uint32_t, uint32_t);
extern uint32_t audio_terminal_select_output_mode_5ea2a8(uint32_t tick, int32_t previous);
extern uint32_t audio_terminal_select_output_mode_core_5ea270(uint32_t index);
extern uint8_t audio_uart_device_role_get(void);
extern const char *lv_label_get_text(const void *label);
extern void lv_label_set_text(void *label, const char *text);
extern uint32_t audio_terminal_thinking_word_sync_5ec3a4(uint32_t session, const char *text);
extern void audio_terminal_elapsed_refresh_5e4902(void);
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t, const char *, const char *, const char *,
                               uint32_t, const char *, ...);
extern uint32_t compressed_log_output(uint32_t, const char *, const char *, ...);

static const char module[] = "terminal.ui";
static const char path[] =
    G2_STOCK_ROOT "\\app\\gui\\terminal\\terminal_ui.c";
static const char function[] = "terminal_ui_status_switch_to_processing_thinking";
static const char switched[] = "thinking word switched: index=%u tick=%lu";
static const char switched_short[] = "[terminal.ui]thinking word switched: index=%u tick=%lu";
static const char debounced[] = "thinking word switch debounced: index=%u elapsed=%lu";
static const char debounced_short[] =
    "[terminal.ui]thinking word switch debounced: index=%u elapsed=%lu";

static uint32_t state_word(uint32_t offset) {
    return *(const uint32_t *)(const void *)(audio_terminal_ui_state_base + offset);
}

void audio_terminal_control_flags_5e4a6e(uint32_t refresh, uint32_t tick) {
    uint8_t *ui = audio_terminal_ui_state_base;
    uint8_t do_switch = ui[0x27au] == 0u;
    uint32_t elapsed = 0u;
    if (state_word(0x1d8u) == 0u || state_word(0x1dcu) == 0u ||
        state_word(0x1e0u) == 0u || state_word(0x1e8u) == 0u)
        return;
    audio_lv_obj_invalidate_43dfa4(state_word(0x1d8u), 1u);
    (void)audio_terminal_set_label_style_5e482a(state_word(0x1dcu),
                                                  audio_terminal_output_style_20003f80,
                                                  6u, 100u);
    tick &= 0x0fffffffu;
    if ((uint8_t)refresh != 0u && ui[0x27au] != 0u) {
        elapsed = (tick - state_word(0x288u)) & 0x0fffffffu;
        do_switch = elapsed >= 2000u;
    }
    if (do_switch != 0u) {
        int32_t previous = ui[0x27au] != 0u ? (int32_t)ui[0x27bu] : -1;
        ui[0x27bu] = (uint8_t)audio_terminal_select_output_mode_5ea2a8(tick, previous);
        ui[0x27au] = 1u;
        *(uint32_t *)(void *)(ui + 0x288u) = tick;
        if (audio_log_flags() & 2u)
            audio_log_extended(4u, module, path, function, 0xddu, switched,
                               ui[0x27bu], tick);
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            (void)compressed_log_output(0x10800000u, switched_short, switched_short,
                                        ui[0x27bu], tick);
        uint32_t session = *(const uint32_t *)(const void *)(audio_td_state + 0x9534u);
        if (audio_uart_device_role_get() == 1u && session != 0u)
            (void)audio_terminal_thinking_word_sync_5ec3a4(
                session, lv_label_get_text((const void *)(uintptr_t)state_word(0x1e0u)));
    } else {
        (void)audio_terminal_select_output_mode_core_5ea270(ui[0x27bu]);
        if ((uint8_t)refresh != 0u) {
            if (audio_log_flags() & 2u)
                audio_log_extended(4u, module, path, function, 0xe6u, debounced,
                                   ui[0x27bu], elapsed);
            if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
                (void)compressed_log_output(0x10800000u, debounced_short, debounced_short,
                                            ui[0x27bu], elapsed);
        }
    }
    lv_label_set_text((void *)(uintptr_t)state_word(0x1e8u),
                      TUI_TEXT(0, "ID_TERMINAL_TAP_HOLD_TO_STOP"));
    audio_terminal_elapsed_refresh_5e4902();
}

#else
extern uint32_t audio_log_flags(void);
extern void audio_log_extended(uint8_t, const char *, const char *, const char *,
                               uint32_t, const char *, ...);
extern uint32_t compressed_log_output(uint32_t, const char *, const char *, ...);
extern void audio_terminal_output_start_5e4920(void);
extern void audio_terminal_set_output_5e49b0(uint32_t, uint32_t, uint32_t);

static const char module[] = "terminal.ui";
static const char path[] =
    G2_STOCK_ROOT "\\app\\gui\\terminal\\terminal_ui.c";
static const char function[] = "terminal_ui_consume_content_update_trigger";
static const char start_message[] =
    "consume trigger output_start: trigger=0x%lx";
static const char short_start_message[] =
    "[terminal.ui]consume trigger output_start: trigger=0x%lx";
static const char end_message[] = "recv tool_end trigger";
static const char short_end_message[] = "[terminal.ui]recv tool_end trigger";

void audio_terminal_control_flags_5e4a6e(uint32_t trigger,
                                           uint32_t payload) {
    if (trigger == 0u)
        return;
    uint32_t output = trigger & 1u;
    uint32_t tool_end = (trigger >> 1) & 1u;
    uint32_t output_start = (trigger >> 2) & 1u;
    uint32_t output_update = (trigger >> 3) & 1u;

    if (output_start != 0u) {
        if (audio_log_flags() & 2u)
            audio_log_extended(4u, module, path, function, 0xe7u,
                               start_message, trigger);
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            (void)compressed_log_output(0x10400000u, short_start_message,
                                        short_start_message, trigger);
        audio_terminal_output_start_5e4920();
    }
    if (output_update != 0u)
        audio_terminal_set_output_5e49b0(output, 1u, payload);
    if (output != 0u && output_start == 0u && output_update == 0u)
        audio_terminal_set_output_5e49b0(1u, 0u, payload);
    if (tool_end != 0u) {
        if (audio_log_flags() & 2u)
            audio_log_extended(4u, module, path, function, 0xf4u, end_message);
        if ((audio_log_flags() & 1u) || (audio_log_flags() & 4u))
            (void)compressed_log_output(0x10000000u, short_end_message,
                                        short_end_message);
    }
}
#endif /* 2.3.0.24 */
