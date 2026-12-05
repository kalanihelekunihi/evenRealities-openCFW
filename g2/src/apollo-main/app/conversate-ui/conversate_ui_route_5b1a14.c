/* Native Conversate saved/network-error UI route at 0x5b1a14. */
#include <stdint.h>

extern uint32_t audio_conversate_ui_app_id_200743a0;
extern uint32_t audio_uart_page_460084(const char *key);
extern const char *audio_uart_page_45fffe(const char *fallback, uint32_t index);
extern uint32_t audio_conversate_ui_message_send_58bfb2(void *parent, const char *text,
                                                          uint32_t app_id, uint32_t animated,
                                                          uint32_t hold_ms); /* common_exit_prompt_show */

static const char network_error[] = "ID_EVEN_AI_NETWORK_ERROR";
static const char saved[] = "ID_CONVERSATE_SAVED";

#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern void conversate_ui_menu_reset_5c7584(void);
static const char switch_failed[] = "ID_CONVERSATE_SWITCH_FAILED";
#endif

uint32_t audio_conversate_ui_route_5b1a14(uint32_t state, uint32_t value) {
    (void)state;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    /* 922 (0x5c7128): drop pending menu requests first; value 3 = interface switch failed. */
    conversate_ui_menu_reset_5c7584();
    const char *const key = value == 2u ? network_error : value == 3u ? switch_failed : saved;
#else
    const char *const key = value == 2u ? network_error : saved;
#endif
    const uint32_t index = audio_uart_page_460084(key);
    const char *const text = audio_uart_page_45fffe(key, index);
    (void)audio_conversate_ui_message_send_58bfb2(
        (void *)(uintptr_t)audio_conversate_ui_app_id_200743a0, text, 11u, 1u, 0u);
    return 0u;
}
