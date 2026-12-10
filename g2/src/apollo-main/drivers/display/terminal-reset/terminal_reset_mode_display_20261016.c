/* Stock Terminal reset children 0x5eae2c and 0x5e4c84. */
#include <stdint.h>
#include "terminal_ui_state_layout.h"

extern uint8_t audio_terminal_ui_state_base[TUI_SIZE]; /* stock 0x2006e0d0 */
#if G2_FW_AT_LEAST(2, 3, 0, 24)
extern void audio_terminal_event_emit_5eadd4(uint32_t mode, uint32_t mask, const void *payload);
#else
extern void audio_terminal_mode_set_5eae1e(uint32_t mode, uint32_t mask);
#endif
extern void audio_lv_object_call_43ded4(uint32_t object, uint32_t value);
extern void audio_lv_obj_invalidate_43dfa4(uint32_t object, uint32_t value);
#if !G2_FW_AT_LEAST(2, 3, 0, 24)
extern void audio_terminal_processing_prepare_5ea30c(void);
#endif

/* 2.3.0.24 0x609262 (terminal_reset_mode): terminal_event_emit(mode, 0xffff, 0) directly, no mode-set wrapper */
void audio_terminal_reset_mode_5eae2c(uint32_t mode) {
#if G2_FW_AT_LEAST(2, 3, 0, 24)
    audio_terminal_event_emit_5eadd4((uint8_t)mode, 0xffffu, 0);
#else
    audio_terminal_mode_set_5eae1e((uint8_t)mode, 0xffffu);
#endif
}

void audio_terminal_reset_display_5e4c84(uint32_t enabled) {
    uint32_t object = *(const uint32_t *)(const void *)
        (audio_terminal_ui_state_base + TUI_OFF(4u));
    if (object == 0u)
        return;
    if ((uint8_t)enabled != 0u) {
        audio_lv_object_call_43ded4(object, 1u);
    } else if (audio_terminal_ui_state_base[TUI_OFF(0x27eu)] == 0u) {
        audio_lv_obj_invalidate_43dfa4(object, 1u);
#if !G2_FW_AT_LEAST(2, 3, 0, 24) /* 2.3.0.24 0x6035d4 no longer prepares the processing label */
        audio_terminal_processing_prepare_5ea30c();
#endif
    }
}
