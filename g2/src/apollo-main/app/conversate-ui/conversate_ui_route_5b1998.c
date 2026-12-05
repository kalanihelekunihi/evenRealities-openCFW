/* Native Conversate disconnect/saved UI route at 0x5b1998. */
#include <stdint.h>

extern uint32_t audio_conversate_ui_app_id_200743a0;
extern uint8_t audio_uart_device_role_get(void);
extern void audio_system_alert_close_464c36(uint32_t application_id,
                                            uint32_t payload,
                                            uint32_t length,
                                            uint32_t context);
extern uint32_t audio_uart_page_460084(const char *key);
extern const char *audio_uart_page_45fffe(const char *fallback, uint32_t index);
extern uint32_t audio_conversate_ui_message_send_58bfb2(void *parent, const char *text,
                                                          uint32_t app_id, uint32_t animated,
                                                          uint32_t hold_ms); /* common_exit_prompt_show */

static const char bluetooth_disconnect[] = "ID_GENERAL_BLUETOOTH_DISCONNECT";
static const char saved[] = "ID_CONVERSATE_SAVED";

#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern int32_t common_exit_fade_out_5a3b30(void *parent, uint32_t app_id);
#endif

uint32_t audio_conversate_ui_route_5b1998(uint32_t state, uint32_t value) {
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    /* 922 (0x5c6f14): menu exit from the prep-note list fades out; stop at once if the fade can't start. */
    if ((uint8_t)state == 3u && value == 2u) {
        if (common_exit_fade_out_5a3b30((void *)(uintptr_t)audio_conversate_ui_app_id_200743a0, 11u) != 0 &&
            audio_uart_device_role_get() == 1u)
            audio_system_alert_close_464c36(11u, 0u, 0u, 0u);
        return 0u;
    }
#endif
    if ((uint8_t)state == 3u) {
        if (audio_uart_device_role_get() == 1u)
            audio_system_alert_close_464c36(11u, 0u, 0u, 0u);
        return 0u;
    }
    const char *const key = value == 1u ? bluetooth_disconnect : saved;
    const uint32_t index = audio_uart_page_460084(key);
    const char *const text = audio_uart_page_45fffe(key, index);
    (void)audio_conversate_ui_message_send_58bfb2(
        (void *)(uintptr_t)audio_conversate_ui_app_id_200743a0, text, 11u, 0u,
        value == 1u ? 5000u : 0u);
    return 0u;
}
