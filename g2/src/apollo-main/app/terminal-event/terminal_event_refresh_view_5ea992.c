/* Stock Terminal event view refresh at 0x5ea992. (2.3.0.24: same body, UI-state and ring offsets moved). */
#include <stdint.h>
#include "terminal_data_layout.h"
#include "terminal_ui_state_layout.h"

extern uint8_t audio_terminal_ui_state_base[TUI_SIZE]; /* stock 0x2006e0d0 */
extern void audio_terminal_display_status_44ea04(uint32_t, uint32_t, uint32_t);
extern int32_t audio_uart_lv_obj_height_43fdda(void *);
extern void audio_terminal_view_position_5ea926(uint32_t);

void audio_terminal_event_refresh_view_5ea992(void) {
    uint8_t *state = audio_terminal_ui_state_base;
    uint32_t root = *(const uint32_t *)(const void *)(state + TUI_OFF(4u));
    if (root == 0u)
        return;
    uint32_t resource = TD_RING_ADDR();
    uint16_t count = resource != 0u
        ? *(const uint16_t *)(const void *)(uintptr_t)(resource + TD_RING_COUNT_OFF) : 0u;
    if (count == 0u) {
        audio_terminal_display_status_44ea04(root, 0u, 0u);
        state[TUI_OFF(0x28cu)] = 1u;
        return;
    }
    if (state[TUI_OFF(0x28cu)] == 0u)
        return;
    uint32_t current = (uint32_t)audio_uart_lv_obj_height_43fdda((void *)(uintptr_t)root);
    int32_t delta = (int32_t)(*(const uint32_t *)(const void *)(state + TUI_OFF(0x1c8u)) - current);
    if (delta < 0)
        delta = 0;
    audio_terminal_display_status_44ea04(root, (uint32_t)delta, 0u);
    audio_terminal_view_position_5ea926((uint32_t)delta);
}
