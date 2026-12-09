/* Stock Terminal output phrase selector 0x5ea256/0x5ea270/0x5ea2a8. */
#include <stdint.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24 thinking-word helpers 0x6088aa (hash), 0x6088c4 (core: show word INDEX, ignored
 * when >= 10) and 2.3.0.24 0x6088f0 (pick: hash(tick) % 10, stepped past PREVIOUS when equal). */
extern uint8_t audio_terminal_ui_state_base[0x298]; /* stock 0x2006fa18 */
extern void lv_label_set_text(void *label, const char *text);

static const char *const phrases[10] = {
    "Architecting...", "Cogitating...", "Computing...", "Exploring...",
    "Planning...", "Generating...", "Inferring...", "Pondering...",
    "Processing...", "Thinking..."
};

uint32_t audio_terminal_output_hash_5ea256(uint32_t value) {
    value = 0x7feb352du * (value ^ (value >> 16));
    value = 0x846ca68bu * (value ^ (value >> 15));
    return value ^ (value >> 16);
}

uint32_t audio_terminal_select_output_mode_core_5ea270(uint32_t index) {
    uint32_t object = *(const uint32_t *)(const void *)
        (audio_terminal_ui_state_base + 0x1e0u);
    if (object == 0u || (uint8_t)index >= 10u)
        return 0u;
    lv_label_set_text((void *)(uintptr_t)object, phrases[(uint8_t)index]);
    return 0u;
}

uint32_t audio_terminal_select_output_mode_5ea2a8(uint32_t tick, int32_t previous) {
    uint32_t selected = audio_terminal_output_hash_5ea256(tick) % 10u;
    if (previous >= 0 && (uint8_t)selected == (uint8_t)previous)
        selected = ((uint8_t)selected + 1u) % 10u;
    (void)audio_terminal_select_output_mode_core_5ea270((uint8_t)selected);
    return (uint8_t)selected;
}

#else
extern uint8_t audio_terminal_ui_state_base[0x2a0]; /* stock 0x2006e0d0 */
extern void audio_lv_anim_start_49942e(uint32_t object, const void *text);

static const char *const phrases[10] = {
    "Architecting...", "Cogitating...", "Computing...", "Exploring...",
    "Planning...", "Generating...", "Inferring...", "Pondering...",
    "Processing...", "Thinking..."
};

uint32_t audio_terminal_output_hash_5ea256(uint32_t value) {
    value = 0x7feb352du * (value ^ (value >> 16));
    value = 0x846ca68bu * (value ^ (value >> 15));
    return value ^ (value >> 16);
}

uint32_t audio_terminal_select_output_mode_core_5ea270(uint32_t payload) {
    uint32_t object = *(const uint32_t *)(const void *)
        (audio_terminal_ui_state_base + 0x1d4u);
    if (object == 0u)
        return 0u;
    uint32_t selected = audio_terminal_output_hash_5ea256(payload) % 10u;
    audio_lv_anim_start_49942e(object, phrases[selected]);
    return (uint8_t)selected;
}

uint32_t audio_terminal_select_output_mode_5ea2a8(uint32_t payload) {
    return audio_terminal_select_output_mode_core_5ea270(payload);
}
#endif /* 2.3.0.24 */
