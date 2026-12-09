/* Stock terminal processing label helper, 0x5ebfe0..0x5ebff7 (2.3.0.24 0x60b8e8: UI-state offset moved, i18n text). */
#include "terminal_ui_state_layout.h"
#include "terminal_i18n.h"
#include <stdint.h>

extern uint8_t audio_terminal_ui_state_base[TUI_SIZE];
extern const char *audio_uart_page_49942e(uint8_t *, const char *);

static const char processing[] = "[Processing]";

void audio_terminal_ui_processing_label_5ebfe0(void) {
    uint32_t label = *(const uint32_t *)(const void *)(audio_terminal_ui_state_base + TUI_OFF(0x204u));
    if (label != 0u)
        (void)audio_uart_page_49942e((uint8_t *)(uintptr_t)label, TUI_TEXT(processing, "ID_TERMINAL_PROCESSING"));
}
