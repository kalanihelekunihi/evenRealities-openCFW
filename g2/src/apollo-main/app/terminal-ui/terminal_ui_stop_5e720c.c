/* Stock terminal UI teardown 0x5e720c. */
#include <stdint.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 3, 0, 24)
/* 2.3.0.24 terminal_ui_stop 0x605b10: only the list animation and the timer context are stopped
 * here (the services are stopped by the actions themselves), then the 0x298-byte UI block and the
 * root handle are cleared. */
extern void audio_terminal_ui_stop_voice_5896b4(void); /* list_anim_deinit */
extern void audio_terminal_ui_stop_timer_5e7ec4(void);
extern void audio_uart_buffer_zero(void *, uint32_t, uint32_t);
extern uint8_t audio_terminal_ui_state_base[]; /* stock 2.3.0.24 0x2006fa18 */
extern uint32_t audio_terminal_display_queue_handle; /* stock 2.3.0.24 0x20077ea4 */

void audio_terminal_ui_stop_5e720c(void) {
    audio_terminal_ui_stop_voice_5896b4();
    audio_terminal_ui_stop_timer_5e7ec4();
    audio_uart_buffer_zero(audio_terminal_ui_state_base, 0x298u, 0u);
    audio_terminal_display_queue_handle = 0u;
}

#else
extern void audio_terminal_ui_stop_voice_5896b4(void);
extern void audio_terminal_ui_stop_timer_5e7ec4(void);
extern void audio_terminal_ui_stop_service_a_5eceb2(void);
extern void audio_terminal_ui_stop_service_b_5ec268(void);
extern void audio_terminal_ui_stop_service_c_5ebbc6(void);
extern void audio_terminal_ui_stop_service_d_5ec770(void);
extern void audio_terminal_ui_stop_service_e_5ec9c0(void);
extern void audio_uart_buffer_zero(void *, uint32_t, uint32_t);
extern uint8_t audio_terminal_ui_state_base[]; /* stock 0x2006e0d0 */
extern uint32_t audio_terminal_display_queue_handle; /* stock 0x20074a90 */

void audio_terminal_ui_stop_5e720c(void) {
    audio_terminal_ui_stop_voice_5896b4();
    audio_terminal_ui_stop_timer_5e7ec4();
    audio_terminal_ui_stop_service_a_5eceb2();
    audio_terminal_ui_stop_service_b_5ec268();
    audio_terminal_ui_stop_service_c_5ebbc6();
    audio_terminal_ui_stop_service_d_5ec770();
    audio_terminal_ui_stop_service_e_5ec9c0();
    audio_uart_buffer_zero(audio_terminal_ui_state_base, G2_FW_SINCE(2, 2, 9, 22, 0x2a4u, 0x2a0u), 0u); /* 2.2.9.22 0x5fe8a2 */
    audio_terminal_display_queue_handle = 0u;
}
#endif /* 2.3.0.24 */
