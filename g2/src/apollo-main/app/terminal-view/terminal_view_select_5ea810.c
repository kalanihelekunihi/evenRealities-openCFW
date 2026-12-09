/* Stock Terminal 12-row view selection at 0x5ea810. 2.3.0.24: same body, UI-state and ring offsets moved. */
#include <stdint.h>
#include "terminal_data_layout.h"
#include "terminal_ui_state_layout.h"

extern uint8_t audio_terminal_ui_state_base[TUI_SIZE]; /* stock 0x2006e0d0 */
extern void audio_lv_object_flag_43ded4(uint32_t object, uint32_t flag);
extern void audio_terminal_view_row_5ea768(uint32_t slot, uint32_t item_index);

void audio_terminal_view_select_5ea810(uint32_t first) {
    uint8_t *state = audio_terminal_ui_state_base;
    uint32_t resource = TD_RING_ADDR();
    uint16_t count = resource != 0u
        ? *(const uint16_t *)(const void *)(uintptr_t)(resource + TD_RING_COUNT_OFF) : 0u;
    for (uint32_t slot = 0; slot < 12u; ++slot) {
        uint32_t object = *(const uint32_t *)(const void *)(state + TUI_OFF(0xcu) + slot * 4u);
        if (object == 0u)
            continue;
        uint32_t item_index = (uint16_t)first + slot;
        if (item_index >= count)
            audio_lv_object_flag_43ded4(object, 1u);
        else
            audio_terminal_view_row_5ea768(slot, (uint16_t)item_index);
    }
    *(uint16_t *)(void *)(state + TUI_OFF(0x1c0u)) = (uint16_t)first;
    state[TUI_OFF(0x1c2u)] = 1u;
}
