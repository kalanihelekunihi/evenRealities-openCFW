/* Stock terminal result-area cleanup 0x5ec9c0. */
#include <stdint.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24 0x60c34e: the result area slides out (direction 1) instead of being deleted,
 * then the root view is made fully opaque again. */
#include "terminal_ui_state_layout.h"

extern uint8_t audio_terminal_ui_state_base[TUI_SIZE]; /* stock 2.3.0.24 0x2006fa18 */
extern void audio_terminal_slide_out_603a5c(void *, uint32_t);
extern void audio_lv_style_opa_441488(uint32_t object, uint32_t value, uint32_t selector);

void audio_terminal_ui_stop_service_e_5ec9c0(void) {
    uint32_t *const result =
        (uint32_t *)(void *)(audio_terminal_ui_state_base + TUI_OFF(0x224u));
    if (result[0] != 0u) {
        audio_terminal_slide_out_603a5c((void *)(uintptr_t)result[0], 1u);
        result[0] = 0u;
        result[1] = 0u;
        result[2] = 0u;
    }
    uint32_t root = *(const uint32_t *)(const void *)(audio_terminal_ui_state_base + TUI_OFF(0u));
    if (root != 0u)
        audio_lv_style_opa_441488(root, 0xffu, 0u);
}

#else
extern uint8_t audio_terminal_ui_state_base[0x2a0]; /* stock 0x2006e0d0 */
extern void audio_uart_page_delete_event_filter_44d7b8(void *);

void audio_terminal_ui_stop_service_e_5ec9c0(void) {
    uint32_t *const result =
        (uint32_t *)(void *)(audio_terminal_ui_state_base + 0x224u);
    if (result[0] != 0u) {
        audio_uart_page_delete_event_filter_44d7b8(
            (void *)(uintptr_t)result[0]);
        result[0] = 0u;
        result[1] = 0u;
        result[2] = 0u;
    }
}
#endif /* 2.3.0.24 */
