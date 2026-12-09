/* Terminal UI text lookup.  2.3.0.24 replaced the literal English strings of
 * the Terminal UI with i18n ids resolved through
 * lv_i18n_get_singular_by_idx(id, lv_i18n_get_singular_id(id))
 * (stock 2.3.0.24 0x45e5ea / 0x45e670); older builds pass the literal. */
#ifndef TERMINAL_I18N_H
#define TERMINAL_I18N_H
#include <stdint.h>

#if G2_FW_AT_LEAST(2, 3, 0, 24)
extern uint32_t audio_uart_page_460084(const char *key);
extern const char *audio_uart_page_45fffe(const char *key, uint32_t index);
#define TUI_TEXT(old, id) audio_uart_page_45fffe((id), audio_uart_page_460084(id))
#else
#define TUI_TEXT(old, id) (old)
#endif

#endif
