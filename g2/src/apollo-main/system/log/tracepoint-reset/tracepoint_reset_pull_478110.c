/* Stock Main 0x478110: reset BLE connection parameter timer for a pull. */
#include <stdint.h>
#include "g2_fw_version.h"
extern volatile uint8_t audio_ble_current_conn_mode;
extern void audio_ble_connect_param_request(uint8_t);
extern uint32_t audio_event_loop_remove_delayed(void (*)(void));
extern void audio_event_loop_push_delayed(void (*)(void),uint32_t,uint32_t);
#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern void app_connect_param_pending_mode_set(uint8_t mode); /* 2.2.9.22 0x47a686 */
#endif

volatile uint8_t audio_tracepoint_pull_connection_flag_20074f8f
    __attribute__((section(".bss.opencfw.tracepoint.pull_connection_flag"),used));

#if G2_FW_AT_LEAST(2, 3, 0, 24)
extern void _postIntent(uint8_t kind,uint16_t arg); /* 2.3.0.24 0x47c5a0 */
/* 2.3.0.24 ble_state_skip_manual_start 0x47d6cc: posts intent kind 1 (arg: also arm the slow fallback);
 * _intentApply 0x47c814 does the rest. */
void audio_tracepoint_reset_pull_478110(uint8_t delayed) {
    _postIntent(1u,delayed!=0u?1u:0u);
}
#else
void audio_tracepoint_reset_pull_478110(uint8_t delayed) {
    void (*callback)(void)=(void (*)(void))audio_ble_connect_param_request;
    if(audio_tracepoint_pull_connection_flag_20074f8f!=0u)
        audio_ble_current_conn_mode=0xa4u;
#if G2_FW_AT_LEAST(2, 2, 9, 22)
    /* 2.2.9.22 ble_state_skip_manual_start 0x47c18c: record the fast request as the newest one. */
    app_connect_param_pending_mode_set(0xa3u);
#endif
    (void)audio_event_loop_remove_delayed(callback);
    if(delayed!=0u)
        audio_event_loop_push_delayed(callback,0xa4u,60000u);
    audio_event_loop_push_delayed(callback,0xa3u,0u);
}
#endif
