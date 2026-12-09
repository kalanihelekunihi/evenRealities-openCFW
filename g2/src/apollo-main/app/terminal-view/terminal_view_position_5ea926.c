/* Stock Terminal view-position decision at 0x5ea926. 2.3.0.24: same body, UI-state and ring offsets moved. */
#include <stdint.h>
#include "terminal_data_layout.h"
#include "terminal_ui_state_layout.h"

extern uint8_t audio_terminal_ui_state_base[TUI_SIZE]; /* stock 0x2006e0d0 */
extern uint32_t audio_terminal_view_index_5ea8ce(uint32_t position);
extern void audio_terminal_view_select_5ea810(uint32_t index);

void audio_terminal_view_position_5ea926(uint32_t position) {
    uint8_t *state = audio_terminal_ui_state_base;
    if (*(const uint32_t *)(const void *)(state + TUI_OFF(8u)) == 0u)
        return;
    uint32_t resource = TD_RING_ADDR();
    uint16_t count = resource != 0u
        ? *(const uint16_t *)(const void *)(uintptr_t)(resource + TD_RING_COUNT_OFF) : 0u;
    if (count == 0u)
        return;
    uint16_t index = (uint16_t)audio_terminal_view_index_5ea8ce(position);
    if (state[TUI_OFF(0x1c2u)] != 0u &&
        *(const uint16_t *)(const void *)(state + TUI_OFF(0x1c0u)) == index)
        return;
    audio_terminal_view_select_5ea810(index);
}
