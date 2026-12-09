/* Stock Terminal position-to-item binary search at 0x5ea868. 2.3.0.24: same body, UI-state and ring offsets moved. */
#include <stdint.h>
#include "terminal_data_layout.h"
#include "terminal_ui_state_layout.h"

extern uint8_t audio_terminal_ui_state_base[TUI_SIZE]; /* stock 0x2006e0d0 */

uint32_t audio_terminal_position_index_5ea868(uint32_t position) {
    uint32_t resource = TD_RING_ADDR();
    uint16_t count = resource != 0u
        ? *(const uint16_t *)(const void *)(uintptr_t)(resource + TD_RING_COUNT_OFF) : 0u;
    if (count == 0u)
        return 0u;
    int32_t target = (int32_t)position;
    if (target < 0)
        target = 0;
    uint32_t low = 0u;
    uint32_t high = count;
    uint32_t result = 0u;
    while ((uint16_t)low < (uint16_t)high) {
        uint32_t middle = ((uint16_t)high + low) >> 1;
        int32_t offset = *(const int32_t *)(const void *)
            (audio_terminal_ui_state_base + TUI_OFF(0xbcu) + (uint16_t)middle * 4u);
        if (target >= offset) {
            result = middle;
            low = middle + 1u;
        } else {
            high = middle;
        }
    }
    return (uint16_t)result;
}
