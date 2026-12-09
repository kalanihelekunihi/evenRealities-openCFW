/* Stock terminal UI cleanup children at 0x5ec268, 0x5ebbc6 and 0x5ec770.
 * 2.3.0.24 (0x60bba0, 0x609ff2, 0x60c0da): UI-state offsets moved, the panel slides out
 * (0x603a5c) instead of being deleted at once, and the display-state notify is sent
 * directly as state 3 with the current session id (store +0x9534). */
#include <stdint.h>
#include "terminal_ui_state_layout.h"

extern uint8_t audio_terminal_ui_state_base[TUI_SIZE]; /* stock 0x2006e0d0 */
#if G2_FW_AT_LEAST(2, 3, 0, 24)
extern uint8_t audio_td_state[];
extern void audio_terminal_slide_out_603a5c(void *, uint32_t);
extern void audio_terminal_pb_encode_display_state_5ceffa(uint32_t, uint32_t, uint32_t);
#else
extern void *audio_uart_lv_obj_parent_44dca2(void *);
extern void audio_uart_page_delete_event_filter_44d7b8(void *);
extern uint32_t audio_td_counter_b_get(void);
extern void audio_terminal_ui_event_5e5484(uint32_t, uint32_t, uint32_t);
#endif
extern void audio_uart_display_audio_reset_441488(uint32_t, uint32_t, uint32_t);

static uint32_t load32(uint32_t offset) {
    return *(uint32_t *)(void *)(audio_terminal_ui_state_base + offset);
}

static void store32(uint32_t offset, uint32_t value) {
    *(uint32_t *)(void *)(audio_terminal_ui_state_base + offset) = value;
}

static void stop_service(uint32_t offset, uint32_t count, uint32_t clear_byte) {
    uint32_t object = load32(offset);
    if (object != 0u) {
#if G2_FW_AT_LEAST(2, 3, 0, 24)
        audio_terminal_slide_out_603a5c((void *)(uintptr_t)object, 0u);
#else
        void *parent = audio_uart_lv_obj_parent_44dca2((void *)(uintptr_t)object);
        audio_uart_page_delete_event_filter_44d7b8(
            parent != 0 ? parent : (void *)(uintptr_t)object);
#endif
        for (uint32_t index = 0; index < count; ++index)
            store32(offset + index * 4u, 0u);
        if (clear_byte != 0u)
            audio_terminal_ui_state_base[TUI_OFF(0x27cu)] = 0u;
#if G2_FW_AT_LEAST(2, 3, 0, 24)
        audio_terminal_pb_encode_display_state_5ceffa(
            3u, *(const uint32_t *)(const void *)(audio_td_state + 0x9534u), 0u);
#else
        audio_terminal_ui_event_5e5484(4u, audio_td_counter_b_get(), 0u);
#endif
    }
    object = load32(TUI_OFF(0u));
    if (object != 0u)
        audio_uart_display_audio_reset_441488(object, 0xffu, 0u);
}

void audio_terminal_ui_stop_service_b_5ec268(void) {
    stop_service(TUI_OFF(0x1f4u), 8u, 0u);
}

void audio_terminal_ui_stop_service_c_5ebbc6(void) {
    stop_service(TUI_OFF(0x214u), 4u, 1u);
}

void audio_terminal_ui_stop_service_d_5ec770(void) {
    stop_service(TUI_OFF(0x230u), 4u, 0u);
}
