/* Stock Terminal elapsed-time label formatter 0x5e48b8. */
#include <stdint.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24 terminal_elapsed_text 0x6031da: also needs the anchor label at +0x1e8, shows the
 * label and aligns it to the anchor (align 17, x -8, y 0) after setting the text. */
extern uint8_t audio_terminal_ui_state_base[0x298]; /* stock 0x2006fa18 */
extern void audio_lv_label_set_text_fmt_49954c(uint32_t label,
                                                const char *format, ...);
extern void audio_lv_obj_invalidate_43dfa4(uint32_t object, uint32_t redraw);
extern void audio_uart_page_43f6d6(void *, void *, uint32_t, uint32_t, uint32_t);

static const char seconds_format[] = "%lus";
static const char minutes_format[] = "%lum%02lus";

void audio_terminal_elapsed_text_5e48b8(uint32_t seconds) {
    uint32_t label = *(uint32_t *)(void *)(audio_terminal_ui_state_base + 0x1e4u);
    uint32_t anchor = *(uint32_t *)(void *)(audio_terminal_ui_state_base + 0x1e8u);
    if (label == 0u || anchor == 0u)
        return;
    if (seconds < 60u)
        audio_lv_label_set_text_fmt_49954c(label, seconds_format, seconds);
    else
        audio_lv_label_set_text_fmt_49954c(label, minutes_format,
                                            seconds / 60u, seconds % 60u);
    audio_lv_obj_invalidate_43dfa4(label, 1u);
    audio_uart_page_43f6d6((void *)(uintptr_t)label, (void *)(uintptr_t)anchor,
                           17u, (uint32_t)-8, 0u);
}

#else
extern uint8_t audio_terminal_ui_state_base[0x2a0]; /* stock 0x2006e0d0 */
extern void audio_lv_label_set_text_fmt_49954c(uint32_t label,
                                                const char *format, ...);
extern void audio_lv_obj_invalidate_43dfa4(uint32_t object, uint32_t redraw);

static const char seconds_format[] = "%lus";
static const char minutes_format[] = "%lum%02lus";

void audio_terminal_elapsed_text_5e48b8(uint32_t seconds) {
    uint32_t label = *(uint32_t *)(void *)(audio_terminal_ui_state_base + 0x1d8u);
    if (label == 0u)
        return;
    if (seconds < 60u)
        audio_lv_label_set_text_fmt_49954c(label, seconds_format, seconds);
    else
        audio_lv_label_set_text_fmt_49954c(label, minutes_format,
                                            seconds / 60u, seconds % 60u);
    audio_lv_obj_invalidate_43dfa4(label, 1u);
}
#endif /* 2.3.0.24 */
