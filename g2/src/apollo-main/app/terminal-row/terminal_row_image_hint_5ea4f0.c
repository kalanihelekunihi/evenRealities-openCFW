/* Stock Terminal row image inheritance hint at 0x5ea4f0 (2.3.0.24 0x60896c: content entries carry one kind
 * byte at +0; an entry of kind 2 or 3 inherits the image when the previous entry is kind 1 or 5). */
#include <stdint.h>
#include "g2_fw_version.h"

extern uint32_t audio_terminal_item_59737c(uint32_t index);

uint32_t audio_terminal_row_image_hint_5ea4f0(uint32_t index, uint32_t item) {
#if G2_FW_AT_LEAST(2, 3, 0, 24)
    if (item == 0u)
        return 0u;
    const uint8_t kind = *(const uint8_t *)(const void *)(uintptr_t)item;
    if ((kind != 2u && kind != 3u) || (uint16_t)index == 0u)
        return 0u;
    uint32_t previous = audio_terminal_item_59737c((uint16_t)(index - 1u));
    if (previous == 0u)
        return 0u;
    const uint8_t prev_kind = *(const uint8_t *)(const void *)(uintptr_t)previous;
    return prev_kind == 1u || prev_kind == 5u ? 1u : 0u;
#else
    if (item == 0u ||
        *(const uint8_t *)(const void *)(uintptr_t)(item + 1u) != 0u ||
        (uint16_t)index == 0u)
        return 0u;
    uint32_t previous = audio_terminal_item_59737c((uint16_t)(index - 1u));
    if (previous == 0u)
        return 0u;
    return *(const uint8_t *)(const void *)(uintptr_t)(previous + 1u) == 1u ? 1u : 0u;
#endif
}
